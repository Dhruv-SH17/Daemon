#include "solution.hpp"
#include "harness.hpp"
#include <thread>

static cpu_set_t mask() {
    cpu_set_t s;
    CPU_ZERO(&s);
    ::sched_getaffinity(0, sizeof s, &s);
    return s;
}
static std::vector<int> cpus(const cpu_set_t& s) {
    std::vector<int> v;
    for (int i = 0; i < CPU_SETSIZE; ++i)
        if (CPU_ISSET(i, &s)) v.push_back(i);
    return v;
}

SAMPLE("pinned inside the scope, restored after it") {
    const std::vector<int> before = cpus(mask());
    const int cpu = before.back();
    {
        PinnedScope pin(cpu);
        CHECK_EQ(cpus(mask()), std::vector<int>{cpu});
        CHECK_EQ(::sched_getcpu(), cpu);
    }
    CHECK_EQ(cpus(mask()), before);
}

TEST("a restricted mask is restored exactly") {
    const std::vector<int> all = cpus(mask());
    if (all.size() < 3) return;
    cpu_set_t two;
    CPU_ZERO(&two);
    CPU_SET(all[0], &two);
    CPU_SET(all[1], &two);
    CHECK_EQ(::sched_setaffinity(0, sizeof two, &two), 0);
    { PinnedScope pin(all[1]); }
    CHECK_EQ(cpus(mask()), (std::vector<int>{all[0], all[1]}));
}

TEST("guards nest") {
    const std::vector<int> all = cpus(mask());
    if (all.size() < 2) return;
    PinnedScope outer(all[0]);
    {
        PinnedScope inner(all[1]);
        CHECK_EQ(cpus(mask()), std::vector<int>{all[1]});
    }
    CHECK_EQ(cpus(mask()), std::vector<int>{all[0]});
}

TEST("only the calling thread is pinned") {
    const std::vector<int> all = cpus(mask());
    if (all.size() < 2) return;
    std::vector<int> inside;
    std::vector<int> main_mask;
    std::atomic<int> stage{0};
    std::thread t([&] {
        PinnedScope pin(all[1]);
        inside = cpus(mask());
        stage = 1;
        while (stage != 2) std::this_thread::yield();
    });
    while (stage != 1) std::this_thread::yield();
    main_mask = cpus(mask());
    stage = 2;
    t.join();
    CHECK_EQ(inside, std::vector<int>{all[1]});
    CHECK_EQ(main_mask, all);
}

TEST("a CPU that can't be used throws and changes nothing") {
    const std::vector<int> before = cpus(mask());
    for (int cpu : {-1, CPU_SETSIZE - 1, CPU_SETSIZE, 1 << 20}) {
        CHECK_THROWS_AS(PinnedScope(cpu), std::system_error);
        CHECK_EQ(cpus(mask()), before);
    }
}
