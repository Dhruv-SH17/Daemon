#pragma once
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

template <class F>
std::int64_t parallel_sum(std::size_t n, unsigned threads, F f) {
    std::vector<std::int64_t> results(threads);  // one element per thread, so nothing is shared
    std::vector<std::thread> workers;
    for (unsigned t = 0; t < threads; ++t) {
        workers.emplace_back([&, t] {
            std::int64_t sum = 0;  // a local, so the hot loop doesn't write to a shared cache line
            for (std::size_t i = n / threads * t; i < n / threads * (t + 1); ++i) sum += f(i);
            results[t] = sum;
        });
    }
    std::int64_t total = 0;
    for (unsigned t = 0; t < threads; ++t) {
        workers[t].join();  // after this, the thread's write to results[t] is visible here
        total += results[t];
    }
    return total;
}
