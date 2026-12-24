#include "solution.hpp"
#include "harness.hpp"
#include <csignal>
#include <fcntl.h>
#include <memory>
#include <sys/time.h>

struct Pipe {
    int r, w;
    Pipe() {
        int f[2];
        CHECK_EQ(::pipe(f), 0);
        r = f[0], w = f[1];
    }
    ~Pipe() { ::close(r), close_write(); }
    void close_write() { if (w >= 0) ::close(w); w = -1; }
    void put() { CHECK_EQ(::write(w, "x", 1), 1); }
    void take() { char c; CHECK_EQ(::read(r, &c, 1), 1); }
};

SAMPLE("calls the callback while there is data") {
    EventLoop loop;
    Pipe p;
    int calls = 0;
    CHECK(loop.add(p.r, [&] { p.take(); ++calls; }));
    CHECK_EQ(loop.run_once(0), 0);
    p.put();
    p.put();
    CHECK_EQ(loop.run_once(1000), 1);
    CHECK_EQ(loop.run_once(1000), 1);  // level-triggered: one byte was left
    CHECK_EQ(loop.run_once(0), 0);
    CHECK_EQ(calls, 2);
}

SAMPLE("add and remove report what they did") {
    EventLoop loop;
    Pipe p;
    CHECK(loop.add(p.r, [] {}));
    CHECK(!loop.add(p.r, [] {}));
    CHECK(loop.remove(p.r));
    CHECK(!loop.remove(p.r));
    CHECK(!loop.add(-1, [] {}));
    CHECK(!loop.remove(-1));
    p.put();
    CHECK_EQ(loop.run_once(0), 0);
    CHECK(loop.add(p.r, [&] { p.take(); }));
    CHECK_EQ(loop.run_once(1000), 1);
}

TEST("a hang-up is reported, and a callback can remove itself") {
    EventLoop loop;
    Pipe p;
    int calls = 0;
    // The captured string is on the heap, so using it after the callback is destroyed is detected.
    loop.add(p.r, [&, name = std::string(100, 'n')] {
        char c;
        if (::read(p.r, &c, 1) == 0) loop.remove(p.r);
        calls += name.size() == 100;
    });
    p.close_write();
    CHECK_EQ(loop.run_once(1000), 1);
    CHECK_EQ(loop.run_once(0), 0);
    CHECK_EQ(calls, 1);
}

TEST("removing a descriptor whose event is already collected") {
    EventLoop loop;
    Pipe a, b;
    int calls = 0;
    loop.add(a.r, [&] { ++calls; loop.remove(b.r); });
    loop.add(b.r, [&] { ++calls; loop.remove(a.r); });
    a.put();
    b.put();
    CHECK_EQ(loop.run_once(1000), 1);
    CHECK_EQ(calls, 1);
}

TEST("a reused descriptor number doesn't get the old event") {
    EventLoop loop;
    auto a = std::make_unique<Pipe>(), b = std::make_unique<Pipe>();
    int fresh = 0;
    auto replace = [&](std::unique_ptr<Pipe>& victim) {
        const int number = victim->r;
        CHECK(loop.remove(number));
        Pipe quiet;
        ::dup2(quiet.r, number);  // closes the old pipe and reuses its number
        std::swap(victim->w, quiet.w);  // so the new pipe stays open
        CHECK(loop.add(number, [&fresh] { ++fresh; }));
    };
    loop.add(a->r, [&] { a->take(); replace(b); });
    loop.add(b->r, [&] { b->take(); replace(a); });
    a->put();
    b->put();
    CHECK_EQ(loop.run_once(1000), 1);
    CHECK_EQ(fresh, 0);
}

TEST("64 ready descriptors in one call") {
    EventLoop loop;
    std::vector<std::unique_ptr<Pipe>> pipes;
    std::vector<int> calls(64);
    for (std::size_t i = 0; i < 64; ++i) {
        pipes.push_back(std::make_unique<Pipe>());
        loop.add(pipes[i]->r, [&, i] { pipes[i]->take(); ++calls[i]; });
        pipes[i]->put();
    }
    CHECK_EQ(loop.run_once(1000), 64);
    CHECK_EQ(calls, std::vector<int>(64, 1));
}

TEST("many callbacks added during one call") {
    EventLoop loop;
    Pipe p, q;
    q.put();
    std::vector<int> extra;
    int early = 0;
    loop.add(p.r, [&] {
        p.take();
        for (int i = 0; i < 200; ++i) {
            extra.push_back(::dup(q.r));
            loop.add(extra.back(), [&early] { ++early; });
        }
    });
    p.put();
    CHECK_EQ(loop.run_once(1000), 1);
    CHECK_EQ(early, 0);
    CHECK(loop.run_once(1000) >= 64);
    for (int fd : extra) loop.remove(fd), ::close(fd);
}

TEST("a signal ends the wait with 0") {
    struct sigaction sa {};
    sa.sa_handler = [](int) {};
    ::sigaction(SIGALRM, &sa, nullptr);
    itimerval once{{0, 0}, {0, 50'000}};
    EventLoop loop;
    ::setitimer(ITIMER_REAL, &once, nullptr);
    CHECK_EQ(loop.run_once(2000), 0);
}

TEST("the loop closes only its own descriptor") {
    Pipe p;
    const int probe = ::dup(0);
    ::close(probe);
    { EventLoop loop; loop.add(p.r, [] {}); }
    CHECK(::fcntl(p.r, F_GETFD) != -1);
    const int again = ::dup(0);
    CHECK_EQ(again, probe);
    ::close(again);
}
