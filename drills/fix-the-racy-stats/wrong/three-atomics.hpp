#pragma once
#include <atomic>
#include <cstdint>

struct Summary {
    std::int64_t count = 0;
    std::int64_t total = 0;
    std::int64_t max = 0;
};

class LatencyStats {
public:
    void record(std::int64_t ns) {
        count_.fetch_add(1);
        total_.fetch_add(ns);
        std::int64_t seen = max_.load();
        while (seen < ns && !max_.compare_exchange_weak(seen, ns)) {}
    }

    Summary summary() const { return {count_.load(), total_.load(), max_.load()}; }

private:
    std::atomic<std::int64_t> count_{0}, total_{0}, max_{0};
};
