#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <cerrno>
#include <csignal>
#include <dirent.h>
#include <fcntl.h>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <utility>
#include <vector>

// Replaces the C library's epoll_ctl, to record how descriptors are registered.
static int g_registered = 0, g_not_edge_triggered = 0;
extern "C" int epoll_ctl(int epfd, int op, int fd, struct epoll_event* event) noexcept {
    if (op != EPOLL_CTL_DEL && event) {
        ++g_registered;
        if (!(event->events & EPOLLET)) ++g_not_edge_triggered;
    }
    return static_cast<int>(::syscall(SYS_epoll_ctl, epfd, op, fd, event));
}

// Writing to a closed descriptor then fails a check, rather than killing the process.
[[maybe_unused]] static const auto g_ignore_sigpipe = std::signal(SIGPIPE, SIG_IGN);

std::string text(CloseReason r) {
    switch (r) {
        case CloseReason::eof: return "eof";
        case CloseReason::truncated: return "truncated";
        case CloseReason::oversized: return "oversized";
        case CloseReason::error: return "error";
    }
    return "an invalid reason";
}

// Records callbacks for each descriptor. A close is recorded as "<eof>", after the frames.
struct Log {
    std::map<int, std::vector<std::string>> by_fd;
    void on_frame(int fd, std::span<const std::byte> p) {
        std::string s(p.size(), '\0');
        for (std::size_t i = 0; i < p.size(); ++i) s[i] = static_cast<char>(p[i]);
        by_fd[fd].push_back(s);
    }
    void on_close(int fd, CloseReason r) { by_fd[fd].push_back("<" + text(r) + ">"); }
};
using Lines = std::vector<std::string>;

std::string header(std::uint32_t n) {
    std::string s;
    for (int shift = 24; shift >= 0; shift -= 8) s += static_cast<char>(n >> shift & 0xFF);
    return s;
}
std::string frame(const std::string& payload) { return header(static_cast<std::uint32_t>(payload.size())) + payload; }

struct Pair {
    int reader = -1, writer = -1;
};
Pair socket_pair() {
    int s[2];
    CHECK_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, s), 0);
    return {s[0], s[1]};
}
Pair pipe_pair() {
    int s[2];
    CHECK_EQ(::pipe(s), 0);
    return {s[0], s[1]};
}
void send_all(int fd, const std::string& s) {
    CHECK_EQ(::write(fd, s.data(), s.size()), static_cast<ssize_t>(s.size()));
}
bool is_open(int fd) { return ::fcntl(fd, F_GETFD) >= 0; }
int count_open() {
    int n = 0;
    DIR* d = ::opendir("/proc/self/fd");
    CHECK(d != nullptr);
    while (::readdir(d)) ++n;
    ::closedir(d);
    return n;
}

SAMPLE("the example from the description") {
    const Pair p = socket_pair();
    FrameReader reader(1024);
    CHECK(reader.add(p.reader));
    Log log;
    send_all(p.writer, std::string("\0\0\0\2hi\0\0", 8));
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"hi"}));
    send_all(p.writer, std::string("\0\1!", 3));
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"hi", "!"}));
    ::close(p.writer);
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"hi", "!", "<eof>"}));
    CHECK_EQ(reader.poll_once(0, log), 0);
    CHECK_MSG(!is_open(p.reader), "the descriptor wasn't closed after EOF");
}

SAMPLE("two descriptors are kept apart") {
    const Pair a = socket_pair(), b = pipe_pair();
    FrameReader reader(100);
    CHECK(reader.add(a.reader));
    CHECK(reader.add(b.reader));
    Log log;
    const std::string fa = frame("from a"), fb = frame("from b");
    send_all(a.writer, fa.substr(0, 7));
    send_all(b.writer, fb.substr(0, 2));
    while (reader.poll_once(0, log)) {}
    CHECK_EQ(log.by_fd.size(), 0);
    send_all(b.writer, fb.substr(2));
    send_all(a.writer, fa.substr(7));
    while (reader.poll_once(0, log)) {}
    CHECK_EQ(log.by_fd[a.reader], (Lines{"from a"}));
    CHECK_EQ(log.by_fd[b.reader], (Lines{"from b"}));
    ::close(a.writer);
    ::close(b.writer);
}

TEST("add makes the descriptor non-blocking and edge-triggered") {
    const Pair p = pipe_pair();
    FrameReader reader(100);
    CHECK(reader.add(p.reader));
    CHECK_MSG(::fcntl(p.reader, F_GETFL) & O_NONBLOCK, "the descriptor is still in blocking mode");
    CHECK_EQ(g_registered, 1);
    CHECK_MSG(g_not_edge_triggered == 0, "the descriptor was registered without EPOLLET");
    ::close(p.writer);
}

TEST("add refuses a bad, unsupported or repeated descriptor") {
    FrameReader reader(100);
    CHECK_EQ(reader.add(-1), false);
    const int file = ::open("/proc/self/exe", O_RDONLY);  // epoll doesn't support regular files
    CHECK(file >= 0);
    CHECK_EQ(reader.add(file), false);
    CHECK_MSG(is_open(file), "add returned false, but closed the caller's descriptor");
    ::close(file);
    const Pair p = pipe_pair();
    CHECK(reader.add(p.reader));
    CHECK_EQ(reader.add(p.reader), false);
    CHECK(is_open(p.reader));
    Log log;
    send_all(p.writer, frame("still works"));
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"still works"}));
    ::close(p.writer);
}

TEST("data that arrived before add is read") {
    const Pair p = socket_pair();
    send_all(p.writer, frame("early"));
    FrameReader reader(100);
    CHECK(reader.add(p.reader));
    Log log;
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"early"}));
    ::close(p.writer);
}

TEST("one call drains everything that's waiting") {
    const Pair p = socket_pair();
    FrameReader reader(20'000);
    CHECK(reader.add(p.reader));
    Lines want;
    std::string all;
    for (int i = 0; i < 6; ++i) {
        want.push_back(std::string(10'000, static_cast<char>('a' + i)));
        all += frame(want.back());
    }
    for (int i = 0; i < 1000; ++i) {
        want.push_back(std::to_string(i));
        all += frame(want.back());
    }
    send_all(p.writer, all);
    Log log;
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_MSG(log.by_fd[p.reader].size() == want.size(),
              "delivered " + std::to_string(log.by_fd[p.reader].size()) + " of 1006 waiting frames in one call");
    CHECK(log.by_fd[p.reader] == want);
    ::close(p.writer);
}

TEST("frames, then EOF, in one call") {
    for (bool use_pipe : {false, true}) {
        const Pair p = use_pipe ? pipe_pair() : socket_pair();
        FrameReader reader(100);
        CHECK(reader.add(p.reader));
        send_all(p.writer, frame("one") + frame("") + frame("three"));
        ::close(p.writer);
        Log log;
        CHECK_EQ(reader.poll_once(0, log), 1);
        CHECK_EQ(log.by_fd[p.reader], (Lines{"one", "", "three", "<eof>"}));
        CHECK(!is_open(p.reader));
    }
}

TEST("EOF at every point in a frame") {
    const std::string whole = frame("abc");
    for (std::size_t cut = 0; cut <= whole.size(); ++cut) {
        const Pair p = socket_pair();
        FrameReader reader(100);
        CHECK(reader.add(p.reader));
        send_all(p.writer, frame("first") + whole.substr(0, cut));
        ::close(p.writer);
        Log log;
        CHECK_EQ(reader.poll_once(0, log), 1);
        Lines want{"first"};
        if (cut == whole.size()) want.push_back("abc");
        want.push_back(cut == 0 || cut == whole.size() ? "<eof>" : "<truncated>");
        CHECK_EQ(log.by_fd[p.reader], want);
        CHECK(!is_open(p.reader));
    }
}

TEST("a frame that arrives one byte at a time") {
    const Pair p = socket_pair();
    FrameReader reader(100);
    CHECK(reader.add(p.reader));
    Log log;
    const std::string all = frame("slow") + frame("") + frame("x");
    std::size_t seen = 0;
    for (std::size_t i = 0; i < all.size(); ++i) {
        send_all(p.writer, all.substr(i, 1));
        CHECK_EQ(reader.poll_once(0, log), 1);
        const std::size_t want = i + 1 >= all.size() ? 3 : i + 1 >= 12 ? 2 : i + 1 >= 8 ? 1 : 0;
        CHECK_EQ(log.by_fd[p.reader].size(), want);
        seen = want;
    }
    CHECK_EQ(seen, 3);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"slow", "", "x"}));
    ::close(p.writer);
}

TEST("the size limit is exact") {
    const Pair p = socket_pair();
    FrameReader reader(5);
    CHECK(reader.add(p.reader));
    Log log;
    send_all(p.writer, frame("12345") + frame("1234") + frame("123456") + frame("ok"));
    CHECK_EQ(reader.poll_once(0, log), 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"12345", "1234", "<oversized>"}));
    CHECK_MSG(!is_open(p.reader), "the descriptor wasn't closed after an oversized frame");
    CHECK_EQ(reader.poll_once(0, log), 0);
    ::close(p.writer);
}

TEST("an oversized header closes at once, without waiting for the payload") {
    for (std::uint32_t length : {101u, 0x80000000u, 0xFFFFFFFFu}) {
        const Pair p = socket_pair();
        FrameReader reader(100);
        CHECK(reader.add(p.reader));
        Log log;
        const std::string h = header(length);
        send_all(p.writer, h.substr(0, 3));
        CHECK_EQ(reader.poll_once(0, log), 1);
        CHECK_EQ(log.by_fd.size(), 0);
        send_all(p.writer, h.substr(3));
        CHECK_EQ(reader.poll_once(0, log), 1);
        CHECK_EQ(log.by_fd[p.reader], (Lines{"<oversized>"}));
        CHECK(!is_open(p.reader));
        ::close(p.writer);
    }
}

TEST("a failed read is reported as an error") {
    const Pair p = socket_pair();
    FrameReader reader(100);
    CHECK(reader.add(p.reader));
    send_all(p.reader, "never read by the peer");
    ::close(p.writer);  // closing with unread data resets a Unix socket
    Log log;
    CHECK(reader.poll_once(0, log) >= 1);
    CHECK_EQ(log.by_fd[p.reader], (Lines{"<error>"}));
    CHECK(!is_open(p.reader));
}

TEST("a reused descriptor number starts fresh") {
    FrameReader reader(100);
    for (const std::string& leftover : {std::string("\0\0", 2), frame("abcdef").substr(0, 7), header(5000)}) {
        const Pair a = socket_pair();
        CHECK(reader.add(a.reader));
        send_all(a.writer, leftover);
        ::close(a.writer);
        Log log;
        while (reader.poll_once(0, log)) {}
        CHECK_EQ(log.by_fd[a.reader].size(), 1);
        CHECK(!is_open(a.reader));

        Pair b = socket_pair();
        if (b.reader != a.reader) {  // force the same number
            if (b.writer == a.reader) b.writer = ::dup(b.writer);
            CHECK_EQ(::dup2(b.reader, a.reader), a.reader);
            ::close(b.reader);
            b.reader = a.reader;
        }
        log.by_fd.clear();
        CHECK(reader.add(b.reader));
        send_all(b.writer, frame("new"));
        ::close(b.writer);
        while (reader.poll_once(0, log)) {}
        CHECK_EQ(log.by_fd[b.reader], (Lines{"new", "<eof>"}));
    }
}

TEST("closing one descriptor leaves the others working") {
    const Pair a = socket_pair(), b = socket_pair();
    FrameReader reader(100);
    CHECK(reader.add(a.reader));
    CHECK(reader.add(b.reader));
    Log log;
    send_all(b.writer, frame("bee").substr(0, 5));
    send_all(a.writer, header(101));
    while (reader.poll_once(0, log)) {}
    send_all(b.writer, frame("bee").substr(5));
    while (reader.poll_once(0, log)) {}
    CHECK_EQ(log.by_fd[a.reader], (Lines{"<oversized>"}));
    CHECK_EQ(log.by_fd[b.reader], (Lines{"bee"}));
    ::close(a.writer);
    ::close(b.writer);
}

TEST("the destructor closes everything, without calling the handler") {
    const int before = count_open();
    const Pair a = socket_pair(), b = pipe_pair();
    Log log;
    {
        FrameReader reader(100);
        CHECK(reader.add(a.reader));
        CHECK(reader.add(b.reader));
        send_all(a.writer, std::string("\0\0", 2));
        CHECK_EQ(reader.poll_once(0, log), 1);
    }
    CHECK_EQ(log.by_fd.size(), 0);
    CHECK(!is_open(a.reader));
    CHECK(!is_open(b.reader));
    ::close(a.writer);
    ::close(b.writer);
    CHECK_EQ(count_open(), before);
}

TEST("poll_once waits for the timeout when nothing is ready") {
    const Pair p = socket_pair();
    FrameReader reader(100);
    CHECK(reader.add(p.reader));
    Log log;
    const double ns = jh::best_ns(1, [&] { CHECK_EQ(reader.poll_once(50, log), 0); });
    CHECK_MSG(ns > 40e6, "poll_once(50, ...) returned after " + std::to_string(ns / 1e6) + " ms with nothing to read");
    ::close(p.writer);
}

TEST("more ready descriptors than one call may handle") {
    constexpr int n = 200;
    std::vector<Pair> pairs;
    FrameReader reader(100);
    for (int i = 0; i < n; ++i) {
        pairs.push_back(pipe_pair());
        CHECK(reader.add(pairs.back().reader));
        send_all(pairs.back().writer, frame(std::to_string(i)));
    }
    Log log;
    while (reader.poll_once(0, log)) {}
    for (int i = 0; i < n; ++i) {
        const Pair& p = pairs[static_cast<std::size_t>(i)];
        CHECK_EQ(log.by_fd[p.reader], (Lines{std::to_string(i)}));
        ::close(p.writer);
    }
    while (reader.poll_once(0, log)) {}
    for (const Pair& p : pairs) CHECK_EQ(log.by_fd[p.reader].back(), "<eof>");
}

TEST("a frame much larger than the socket's buffer") {
    const Pair p = socket_pair();
    CHECK(::fcntl(p.writer, F_SETFL, O_NONBLOCK) >= 0);
    FrameReader reader(3'000'000);
    CHECK(reader.add(p.reader));
    std::string payload(3'000'000, '\0');
    for (std::size_t i = 0; i < payload.size(); ++i) payload[i] = static_cast<char>(i * 31 % 251);
    const std::string all = frame(payload) + frame("after");
    Log log;
    for (std::size_t sent = 0; sent < all.size();) {
        const ssize_t w = ::write(p.writer, all.data() + sent, all.size() - sent);
        if (w > 0) sent += static_cast<std::size_t>(w);
        else CHECK_EQ(errno, EAGAIN);
        reader.poll_once(0, log);
    }
    while (reader.poll_once(0, log)) {}
    CHECK_EQ(log.by_fd[p.reader].size(), 2);
    CHECK_MSG(log.by_fd[p.reader][0] == payload, "the large payload was corrupted");
    CHECK_EQ(log.by_fd[p.reader][1], "after");
    ::close(p.writer);
}

TEST("randomised: interleaved connections with arbitrary splits") {
    std::mt19937 rng(12);
    for (int round = 0; round < 60; ++round) {
        struct Conn { Pair p; std::string wire; std::size_t sent = 0; Lines want; bool closed = false; };
        std::vector<Conn> conns(1 + rng() % 8);
        FrameReader reader(300);
        Log log;
        for (Conn& c : conns) {
            c.p = rng() % 2 ? socket_pair() : pipe_pair();
            CHECK(reader.add(c.p.reader));
            for (auto frames = rng() % 30; frames > 0; --frames) {
                c.want.push_back(std::string(rng() % 4 ? rng() % 20 : rng() % 301, static_cast<char>('a' + rng() % 26)));
                c.wire += frame(c.want.back());
            }
            switch (rng() % 3) {
                case 0: c.want.push_back("<eof>"); break;
                case 1: {
                    const std::string tail = frame(std::string(50, 'x'));
                    c.wire += tail.substr(0, 1 + rng() % (tail.size() - 1));
                    c.want.push_back("<truncated>");
                    break;
                }
                default:
                    c.wire += header(301);
                    c.want.push_back("<oversized>");
            }
        }
        for (std::size_t open = conns.size(); open > 0;) {
            Conn& c = conns[rng() % conns.size()];
            if (!c.closed) {
                const std::size_t n = std::min<std::size_t>(1 + rng() % 120, c.wire.size() - c.sent);
                send_all(c.p.writer, c.wire.substr(c.sent, n));
                c.sent += n;
                if (c.sent == c.wire.size()) {
                    ::close(c.p.writer);
                    c.closed = true;
                    --open;
                }
            }
            if (rng() % 3 == 0) reader.poll_once(0, log);
        }
        while (reader.poll_once(0, log)) {}
        for (Conn& c : conns) {
            CHECK_EQ(log.by_fd[c.p.reader], c.want);
            CHECK(!is_open(c.p.reader));
        }
    }
}
