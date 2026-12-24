#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

struct Task {
    int id;
    std::int64_t weight;
    std::int64_t vruntime;
    std::int64_t deadline;
};

inline int pick(const std::vector<Task>& tasks) {
    // Work relative to the smallest vruntime, so that the products fit in 64 bits.
    std::int64_t base = tasks.front().vruntime;
    for (const Task& t : tasks) base = std::min(base, t.vruntime);

    std::int64_t total_weight = 0, weighted_sum = 0;
    for (const Task& t : tasks) {
        total_weight += t.weight;
        weighted_sum += t.weight * (t.vruntime - base);
    }

    const Task* best = nullptr;
    for (const Task& t : tasks) {
        if ((t.vruntime - base) * total_weight > weighted_sum) continue;  // has had more than its share
        if (!best || t.deadline < best->deadline || (t.deadline == best->deadline && t.id < best->id)) best = &t;
    }
    return best->id;  // the smallest vruntime is never above the average, so there is always one
}

inline void charge(Task& task, std::int64_t ran_ns, std::int64_t slice_ns) {
    task.vruntime += ran_ns * 1024 / task.weight;
    if (task.vruntime >= task.deadline) task.deadline = task.vruntime + slice_ns * 1024 / task.weight;
}
