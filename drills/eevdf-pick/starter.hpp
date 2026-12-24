#pragma once
#include <cstdint>
#include <vector>

struct Task {
    int id;
    std::int64_t weight;
    std::int64_t vruntime;
    std::int64_t deadline;
};

inline int pick(const std::vector<Task>& tasks) {
    return tasks.front().id;  // TODO
}

inline void charge(Task& task, std::int64_t ran_ns, std::int64_t slice_ns) {
    (void)task, (void)ran_ns, (void)slice_ns;  // TODO
}
