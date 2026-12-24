#include "solution.hpp"
#include "harness.hpp"
#include <array>
#include <csignal>
#include <sys/time.h>
#include <thread>

using Bytes = std::vector<std::byte>;
static Bytes pattern(std::size_t n) {
    Bytes b(n);
    for (std::size_t i = 0; i < n; ++i) b[i] = static_cast<std::byte>(i * 31 + i / 251);
    return b;
}
struct Pair {
    int a, b;
    Pair() {
        int s[2];
        CHECK_EQ(::socketpair(AF_UNIX, SOCK_STREAM, 0, s), 0);
        a = s[0]; b = s[1];
    }
};
// Sends SIGALRM to this thread every millisecond. Threads started inside the scope don't receive it.
static void block_alarm(int how) {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGALRM);
    pthread_sigmask(how, &set, nullptr);
}
static void start_alarms() {
    struct sigaction sa {};
    sa.sa_handler = [](int) {};
    ::sigaction(SIGALRM, &sa, nullptr);  // no SA_RESTART, so calls really are interrupted
    block_alarm(SIG_UNBLOCK);
    itimerval t{{0, 1000}, {0, 1000}};
    ::setitimer(ITIMER_REAL, &t, nullptr);
}
static void stop_alarms() {
    itimerval t{};
    ::setitimer(ITIMER_REAL, &t, nullptr);
}

SAMPLE("the example") {
    Pair p;
    CHECK(send_all(p.a, std::as_bytes(std::span("hello", 5))));
    std::array<std::byte, 5> in{};
    CHECK(receive_exactly(p.b, in));
    CHECK_EQ(std::memcmp(in.data(), "hello", 5), 0);
    ::close(p.a);
    CHECK(!receive_exactly(p.b, in));
    ::close(p.b);
}

SAMPLE("a message that arrives in pieces") {
    Pair p;
    const Bytes data = pattern(10);
    std::thread writer([&] {
        for (std::size_t i = 0; i < data.size(); i += 2) {
            CHECK_EQ(::write(p.a, data.data() + i, 2), 2);
            ::usleep(2000);
        }
    });
    Bytes in(10);
    CHECK(receive_exactly(p.b, in));
    CHECK(in == data);
    writer.join();
    ::close(p.a);
    ::close(p.b);
}

TEST("empty spans") {
    Pair p;
    CHECK(send_all(p.a, {}));
    CHECK(receive_exactly(p.b, {}));
    ::close(p.a);
    ::close(p.b);
}

TEST("receiving takes only what was asked for") {
    Pair p;
    CHECK(send_all(p.a, std::as_bytes(std::span("abcdef", 6))));
    std::array<std::byte, 4> in{};
    CHECK(receive_exactly(p.b, in));
    char rest[8];
    CHECK_EQ(::read(p.b, rest, sizeof rest), 2);
    CHECK_EQ(rest[0], 'e');
    ::close(p.a);
    ::close(p.b);
}

TEST("the peer closes part-way through") {
    Pair p;
    CHECK(send_all(p.a, std::as_bytes(std::span("abc", 3))));
    ::close(p.a);
    std::array<std::byte, 4> in{};
    CHECK(!receive_exactly(p.b, in));
    ::close(p.b);
}

TEST("sending to a closed peer returns false") {
    Pair p;
    ::close(p.b);
    CHECK(!send_all(p.a, pattern(10)));
    ::close(p.a);
}

TEST("errors return false") {
    std::array<std::byte, 4> buf{};
    CHECK(!send_all(-1, buf));
    CHECK(!receive_exactly(-1, buf));
}

TEST("a large send, interrupted by signals, to a slow reader") {
    Pair p;
    const Bytes data = pattern(3 << 20);
    Bytes in;
    block_alarm(SIG_BLOCK);
    std::thread reader([&] {
        Bytes chunk(100'000);
        for (ssize_t n; (n = ::read(p.b, chunk.data(), chunk.size())) > 0;) {
            in.insert(in.end(), chunk.begin(), chunk.begin() + n);
            ::usleep(1500);
        }
    });
    start_alarms();
    const bool ok = send_all(p.a, data);
    stop_alarms();
    ::close(p.a);
    reader.join();
    CHECK(ok);
    CHECK_EQ(in.size(), data.size());
    CHECK(in == data);
    ::close(p.b);
}

TEST("a slow receive, interrupted by signals") {
    Pair p;
    const Bytes data = pattern(400);
    block_alarm(SIG_BLOCK);
    std::thread writer([&] {
        for (std::size_t i = 0; i < data.size(); i += 20) {
            ::usleep(3000);
            CHECK_EQ(::write(p.a, data.data() + i, 20), 20);
        }
    });
    start_alarms();
    Bytes in(data.size());
    const bool ok = receive_exactly(p.b, in);
    stop_alarms();
    writer.join();
    CHECK(ok);
    CHECK(in == data);
    ::close(p.a);
    ::close(p.b);
}
