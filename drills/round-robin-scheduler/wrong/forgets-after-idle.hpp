#pragma once
#include <algorithm>
#include <cstddef>
#include <deque>
#include <numeric>
#include <vector>

struct Job {
    long arrival;
    long burst;
};

inline std::vector<long> round_robin(const std::vector<Job>& jobs, long quantum, long switch_cost) {
    const std::size_t n = jobs.size();
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return jobs[a].arrival < jobs[b].arrival; });

    std::vector<long> left(n), finish(n);
    for (std::size_t i = 0; i < n; ++i) left[i] = jobs[i].burst;

    std::deque<std::size_t> ready;
    std::size_t next = 0;  // the next arrival, as an index into order
    std::size_t last = n;  // n means that nothing has run yet
    long now = 0;
    const auto admit = [&] {
        while (next < n && jobs[order[next]].arrival <= now) ready.push_back(order[next++]);
    };

    admit();
    while (!ready.empty() || next < n) {
        if (ready.empty()) {
            now = jobs[order[next]].arrival;
            last = n;
            admit();
        }
        const std::size_t job = ready.front();
        ready.pop_front();
        if (last != n && last != job) now += switch_cost;
        last = job;

        const long slice = std::min(quantum, left[job]);
        now += slice;
        left[job] -= slice;
        admit();  // before the current job goes back
        if (left[job] > 0) ready.push_back(job);
        else finish[job] = now;
    }
    return finish;
}
