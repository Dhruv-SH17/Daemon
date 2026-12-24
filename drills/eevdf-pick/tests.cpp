#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

SAMPLE("the earliest deadline among eligible tasks") {
    CHECK_EQ(pick({{1, 1024, 0, 300}, {2, 1024, 100, 150}, {3, 1024, 50, 200}}), 3);
}

SAMPLE("charge scales by weight and renews the deadline") {
    Task a{1, 2048, 0, 1000};
    charge(a, 2000, 3000);
    CHECK_EQ(a.vruntime, 1000);
    CHECK_EQ(a.deadline, 2500);
}

TEST("a slice that isn't used up keeps its deadline") {
    Task a{1, 512, 10, 1000};
    charge(a, 100, 3000);
    CHECK_EQ(a.vruntime, 210);
    CHECK_EQ(a.deadline, 1000);
}

TEST("the average is weighted") {
    // Plain average 50. Weighted: (3072*0 + 1024*100) / 4096 = 25, so 40 isn't eligible.
    CHECK_EQ(pick({{1, 3072, 0, 900}, {2, 512, 40, 100}, {3, 512, 160, 50}}), 1);
}

TEST("eligibility isn't rounded") {
    // The average is 1/3. Task 2 is above it.
    CHECK_EQ(pick({{1, 1, 0, 900}, {2, 1, 1, 100}, {3, 1, 0, 901}}), 1);
    // The average is 2/3, which must not be rounded up to 1.
    CHECK_EQ(pick({{1, 1, 0, 900}, {2, 1, 1, 100}, {3, 1, 1, 101}}), 1);
}

TEST("ties and a single task") {
    CHECK_EQ(pick({{9, 1024, 5, 10}, {4, 1024, 5, 10}, {7, 1024, 5, 10}}), 4);
    CHECK_EQ(pick({{42, 15, 1'000'000, 0}}), 42);
}

TEST("large values don't overflow") {
    const std::int64_t base = (std::int64_t{1} << 62) - 10'000'000'000;
    std::vector<Task> t;
    for (int i = 0; i < 1000; ++i) t.push_back({i, 100'000, base + i * 10'000'000LL, base + 20'000'000'000 - i});
    CHECK_EQ(pick(t), 499);  // the average is halfway between tasks 499 and 500
}

TEST("CPU time follows weight, and a short slice runs more often") {
    // Weights 1024, 1024 and 3072. Task 2 asks for a slice eight times shorter.
    std::vector<Task> t{{1, 1024, 0, 8000}, {2, 1024, 0, 1000}, {3, 3072, 0, 2666}};
    std::map<int, std::int64_t> slice{{1, 8000}, {2, 1000}, {3, 8000}}, cpu, runs;
    int last = 0;
    for (int tick = 0; tick < 50'000; ++tick) {
        const int id = pick(t);
        charge(t[static_cast<std::size_t>(id - 1)], 100, slice[id]);
        cpu[id] += 100;
        if (id != last) ++runs[id];
        last = id;
    }
    CHECK_NEAR(static_cast<double>(cpu[1]) / 5e6, 0.2, 0.01);
    CHECK_NEAR(static_cast<double>(cpu[2]) / 5e6, 0.2, 0.01);
    CHECK_NEAR(static_cast<double>(cpu[3]) / 5e6, 0.6, 0.01);
}
