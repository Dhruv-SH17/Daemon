#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <csignal>
#include <sys/time.h>
#include <thread>

struct Pipe {
    int fds[2];
    Pipe() { CHECK_EQ(::pipe(fds), 0); }
    ~Pipe() { ::close(fds[0]), close_write(); }
    void close_write() { if (fds[1] >= 0) ::close(fds[1]); fds[1] = -1; }
    void put(std::string_view s) { CHECK_EQ(::write(fds[1], s.data(), s.size()), static_cast<ssize_t>(s.size())); }
};

SAMPLE("two writes, then a close") {
    Pipe p;
    std::thread writer([&] {
        p.put("ab");
        ::usleep(50'000);
        p.put("cde");
        ::usleep(20'000);
        p.close_write();
    });
    char buf[5] = {};
    CHECK_EQ(read_exactly(p.fds[0], buf, 4), 4);
    CHECK_EQ(std::string(buf), std::string("abcd"));
    CHECK_EQ(read_exactly(p.fds[0], buf, 4), 1);
    CHECK_EQ(buf[0], 'e');
    CHECK_EQ(read_exactly(p.fds[0], buf, 4), 0);
    writer.join();
}

TEST("never reads past n") {
    Pipe p;
    p.put("123456");
    char buf[8] = "-------";
    CHECK_EQ(read_exactly(p.fds[0], buf, 3), 3);
    CHECK_EQ(std::string(buf), std::string("123----"));
    CHECK_EQ(read_exactly(p.fds[0], buf, 0), 0);
    CHECK_EQ(read_exactly(p.fds[0], buf, 3), 3);
    CHECK_EQ(std::string(buf), std::string("456----"));
}

TEST("much more than the pipe holds") {
    Pipe p;
    std::string sent(1'000'000, ' ');
    for (std::size_t i = 0; i < sent.size(); ++i) sent[i] = static_cast<char>('a' + i % 23);
    std::thread writer([&] { p.put(sent); });
    std::string got(sent.size(), '\0');
    CHECK_EQ(read_exactly(p.fds[0], got.data(), got.size()), static_cast<ssize_t>(got.size()));
    CHECK(got == sent);
    writer.join();
}

TEST("signals don't cut it short") {
    struct sigaction sa {};
    sa.sa_handler = [](int) {};  // no SA_RESTART
    ::sigaction(SIGALRM, &sa, nullptr);
    Pipe p;
    sigset_t alarm;
    sigemptyset(&alarm);
    sigaddset(&alarm, SIGALRM);
    ::pthread_sigmask(SIG_BLOCK, &alarm, nullptr);  // the writer inherits this, so only the reader is interrupted
    std::thread writer([&] {
        for (const char* s : {"ab", "cd", "ef"}) {
            ::usleep(60'000);
            p.put(s);
        }
    });
    ::pthread_sigmask(SIG_UNBLOCK, &alarm, nullptr);
    itimerval every{{0, 10'000}, {0, 10'000}}, off{};
    ::setitimer(ITIMER_REAL, &every, nullptr);
    char buf[7] = {};
    const ssize_t n = read_exactly(p.fds[0], buf, 6);
    ::setitimer(ITIMER_REAL, &off, nullptr);
    writer.join();
    CHECK_EQ(n, 6);
    CHECK_EQ(std::string(buf), std::string("abcdef"));
}

TEST("a real error is reported") {
    char c;
    errno = 0;
    CHECK_EQ(read_exactly(-1, &c, 1), -1);
    CHECK_EQ(errno, EBADF);
}
