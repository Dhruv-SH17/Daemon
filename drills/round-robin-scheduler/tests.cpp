#include "solution.hpp"
#include "harness.hpp"
#include <numeric>
#include <random>

SAMPLE("two jobs with a switch between them") {
    CHECK_EQ(round_robin({{0, 5}, {1, 2}}, 2, 1), (std::vector<long>{9, 5}));
}

SAMPLE("one job never pays for a switch") { CHECK_EQ(round_robin({{3, 10}}, 2, 100), (std::vector<long>{13})); }

TEST("no jobs") { CHECK_EQ(round_robin({}, 2, 1).size(), 0u); }

TEST("an arrival at the end of a slice goes ahead of the running job") {
    CHECK_EQ(round_robin({{0, 4}, {2, 2}}, 2, 0), (std::vector<long>{6, 4}));
}

TEST("jobs may be given in any order, and ties go by index") {
    CHECK_EQ(round_robin({{5, 1}, {0, 1}, {5, 1}, {0, 1}}, 4, 0), (std::vector<long>{6, 1, 7, 2}));
}

TEST("idle time doesn't hide a switch") {
    CHECK_EQ(round_robin({{0, 1}, {10, 1}}, 5, 3), (std::vector<long>{1, 14}));
}

TEST("a job that arrives during a switch is queued before the next slice ends") {
    // 0-2 A, 2-5 switch (C arrives at 4), 5-7 B, 7-10 switch, 10-12 A, 12-15 switch, 15-17 C, ...
    CHECK_EQ(round_robin({{0, 4}, {1, 4}, {4, 2}}, 2, 3), (std::vector<long>{12, 22, 17}));
}

TEST("a huge quantum is first come, first served") {
    CHECK_EQ(round_robin({{0, 100}, {1, 5}, {2, 1}}, 1'000'000'000'000L, 0), (std::vector<long>{100, 105, 106}));
}

TEST("against a simulation that moves one unit at a time") {
    std::mt19937 rng(3);
    for (int round = 0; round < 400; ++round) {
        std::vector<Job> jobs(rng() % 6 + 1);
        for (Job& j : jobs) j = {static_cast<long>(rng() % 12), static_cast<long>(rng() % 7 + 1)};
        const long q = rng() % 4 + 1, cost = rng() % 3;
        // Reference: a clock that ticks, admitting arrivals at every tick.
        std::vector<long> left(jobs.size()), done(jobs.size());
        std::vector<std::size_t> queue;
        std::size_t remaining = jobs.size();
        for (std::size_t i = 0; i < jobs.size(); ++i) left[i] = jobs[i].burst;
        long now = 0;
        int last = -1;
        auto arrive = [&] { for (std::size_t i = 0; i < jobs.size(); ++i) if (jobs[i].arrival == now) queue.push_back(i); };
        arrive();
        while (remaining) {
            if (queue.empty()) { ++now; arrive(); continue; }
            const std::size_t j = queue.front();
            queue.erase(queue.begin());
            if (last != -1 && last != static_cast<int>(j)) for (long c = 0; c < cost; ++c) { ++now; arrive(); }
            last = static_cast<int>(j);
            for (long t = 0; t < q && left[j]; ++t) { --left[j]; ++now; arrive(); }
            if (left[j]) queue.push_back(j);
            else done[j] = now, --remaining;
        }
        CHECK_EQ(round_robin(jobs, q, cost), done);
    }
}
