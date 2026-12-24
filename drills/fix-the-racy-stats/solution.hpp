#pragma once
#include <cstdint>
#include <mutex>

struct Summary {
    std::int64_t count = 0;
    std::int64_t total = 0;
    std::int64_t max = 0;
};

class LatencyStats {
public:
    void record(std::int64_t ns) {
        std::lock_guard lock(mutex_);
        ++data_.count;
        data_.total += ns;
        if (ns > data_.max) data_.max = ns;
    }

    Summary summary() const {
        std::lock_guard lock(mutex_);  // readers need the lock too
        return data_;
    }

private:
    mutable std::mutex mutex_;  // guards data_; mutable so that summary() can lock it
    Summary data_;
};
