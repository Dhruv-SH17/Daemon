#include "solution.hpp"
#include "harness.hpp"
#include <fcntl.h>
#include <poll.h>
#include <thread>

static bool readable(int fd, int timeout_ms = 0) {
    pollfd p{fd, POLLIN, 0};
    return ::poll(&p, 1, timeout_ms) == 1 && (p.revents & POLLIN);
}

SAMPLE("many notifications count as one") {
    Notifier n;
    CHECK(!readable(n.fd()));
    CHECK(!n.consume());
    n.notify();
    n.notify();
    CHECK(readable(n.fd()));
    CHECK(n.consume());
    CHECK(!readable(n.fd()));
    CHECK(!n.consume());
}

TEST("it can be used again") {
    Notifier n;
    for (int i = 0; i < 1000; ++i) {
        n.notify();
        CHECK(n.consume());
        CHECK(!n.consume());
    }
}

TEST("wakes a loop that is asleep") {
    Notifier n;
    std::thread t([&] {
        ::usleep(50'000);
        n.notify();
    });
    CHECK_MSG(readable(n.fd(), 2000), "poll was not woken");
    CHECK(n.consume());
    t.join();
}

TEST("descriptors are closed, and aren't inherited by exec") {
    int fd;
    {
        Notifier n;
        fd = n.fd();
        CHECK((::fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0);
    }
    CHECK_EQ(::fcntl(fd, F_GETFD), -1);
}

THREAD_TEST("no wake-up is lost") {
    Notifier n;
    std::atomic<int> work{0};
    std::thread producer([&] {
        for (int i = 0; i < 20'000; ++i) {
            work.fetch_add(1);
            n.notify();
        }
    });
    int done = 0;
    while (done < 20'000) {
        CHECK_MSG(readable(n.fd(), 5000), "work was waiting, but the loop was not woken");
        n.consume();
        done += work.exchange(0);
    }
    producer.join();
}
