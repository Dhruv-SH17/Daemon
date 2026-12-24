#include "solution.hpp"
#include "harness.hpp"
#include <barrier>
#include <map>
#include <mutex>
#include <vector>

SAMPLE("adds up a small vector with two threads") {
    std::vector<int> v = {5, 1, 4, 2};
    CHECK_EQ(parallel_sum(v.size(), 2, [&](std::size_t i) { return v[i]; }), 12);
}

TEST("every size and thread count") {
    for (std::size_t n = 0; n <= 20; ++n)
        for (unsigned threads = 1; threads <= 6; ++threads) {
            const auto got = parallel_sum(n, threads, [](std::size_t i) { return static_cast<long>(i * i + 1); });
            std::int64_t want = 0;
            for (std::size_t i = 0; i < n; ++i) want += static_cast<std::int64_t>(i * i + 1);
            CHECK_MSG(got == want, "wrong sum for n = " + std::to_string(n) + ", threads = " + std::to_string(threads));
        }
}

TEST("the total can be larger than an int") {
    CHECK_EQ(parallel_sum(10, 3, [](std::size_t) { return 2'000'000'000; }), 20'000'000'000LL);
}

TEST("the threads run at the same time") {
    std::barrier meet(4);  // each call waits here until four threads have arrived
    CHECK_EQ(parallel_sum(4, 4, [&](std::size_t) { meet.arrive_and_wait(); return 1; }), 4);
}

TEST("the work is shared evenly") {
    std::mutex m;
    std::map<std::thread::id, int> calls;
    std::barrier meet(5);
    thread_local bool met = false;
    parallel_sum(103, 5, [&](std::size_t) {
        if (!met) { met = true; meet.arrive_and_wait(); }  // so that thread ids can't be reused
        std::lock_guard lock(m);
        ++calls[std::this_thread::get_id()];
        return 0;
    });
    CHECK_EQ(calls.size(), 5);
    for (auto& [id, n] : calls) CHECK_MSG(n <= 21, "one thread made " + std::to_string(n) + " of the 103 calls");
}

THREAD_TEST("no data races") {
    std::vector<int> v(100'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<int>(i % 7);
    std::int64_t want = 0;
    for (int x : v) want += x;
    for (int round = 0; round < 10; ++round)
        CHECK_EQ(parallel_sum(v.size(), 4, [&](std::size_t i) { return v[i]; }), want);
}
