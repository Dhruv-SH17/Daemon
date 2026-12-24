#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <csignal>
#include <pthread.h>
#include <thread>

SAMPLE("the flag is set by either signal") {
    StopOnSignal stop({SIGINT, SIGTERM});
    CHECK(!stop.stopped());
    CHECK_EQ(stop.signal_number(), 0);
    ::raise(SIGTERM);
    CHECK(stop.stopped());
    CHECK_EQ(stop.signal_number(), SIGTERM);
    ::raise(SIGINT);
    CHECK(stop.stopped());
    CHECK_EQ(stop.signal_number(), SIGTERM);  // the first one
}

TEST("a blocked read is interrupted") {
    StopOnSignal stop({SIGUSR1});
    int fds[2];
    CHECK_EQ(::pipe(fds), 0);
    std::atomic<bool> done{false};
    const pthread_t reader = ::pthread_self();
    std::thread sender([&] {
        while (!done) {  // repeated, in case one arrives before the read starts
            ::usleep(20'000);
            ::pthread_kill(reader, SIGUSR1);
        }
    });
    char c;
    errno = 0;
    const ssize_t n = ::read(fds[0], &c, 1);
    const int error = errno;
    done = true;
    sender.join();
    CHECK_EQ(n, -1);
    CHECK_EQ(error, EINTR);
    CHECK(stop.stopped());
    ::close(fds[0]);
    ::close(fds[1]);
}

static std::atomic<int> g_mine{0};

TEST("the previous handlers come back") {
    struct sigaction mine {};
    mine.sa_handler = [](int) { ++g_mine; };
    ::sigaction(SIGUSR1, &mine, nullptr);
    ::signal(SIGUSR2, SIG_IGN);
    {
        StopOnSignal stop({SIGUSR1, SIGUSR2});
        ::raise(SIGUSR1);
        CHECK(stop.stopped());
        CHECK_EQ(g_mine.load(), 0);
    }
    ::raise(SIGUSR1);
    CHECK_EQ(g_mine.load(), 1);
    ::raise(SIGUSR2);  // ignored again
    struct sigaction now {};
    ::sigaction(SIGUSR2, nullptr, &now);
    CHECK(now.sa_handler == SIG_IGN);
}

TEST("a new guard starts clear") {
    {
        StopOnSignal stop({SIGTERM});
        ::raise(SIGTERM);
        CHECK(stop.stopped());
    }
    StopOnSignal stop({SIGTERM});
    CHECK(!stop.stopped());
}
