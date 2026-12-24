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
        ++data_.count;
        data_.total += ns;
        if (ns > data_.max) data_.max = ns;
    }

    Summary summary() const { return data_; }

private:
    Summary data_;
};
