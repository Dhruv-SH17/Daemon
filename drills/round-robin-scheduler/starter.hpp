#pragma once
#include <vector>

struct Job {
    long arrival;
    long burst;
};

inline std::vector<long> round_robin(const std::vector<Job>& jobs, long quantum, long switch_cost) {
    (void)quantum, (void)switch_cost;  // TODO
    return std::vector<long>(jobs.size());
}
