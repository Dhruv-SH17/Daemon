#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

struct Dependency {
    int before;
    int after;  // can only start once `before` has finished
};

struct Schedule {
    std::int64_t finish;              // when the last stage ends
    std::vector<std::int64_t> start;  // the earliest start of each stage
    std::vector<int> critical;        // a chain of stages that sets the finish time
};

inline Schedule plan(const std::vector<std::int64_t>& duration, const std::vector<Dependency>& deps) {
    const std::size_t n = duration.size();
    std::vector<std::vector<std::size_t>> next(n);
    std::vector<int> waiting_for(n, 0);
    for (const auto& [before, after] : deps) {
        next[static_cast<std::size_t>(before)].push_back(static_cast<std::size_t>(after));
        ++waiting_for[static_cast<std::size_t>(after)];
    }

    Schedule s{0, std::vector<std::int64_t>(n, 0), {}};
    std::vector<std::size_t> held_by(n, n);  // the dependency that sets the start, or n
    std::vector<std::size_t> order;          // topological order, which is also the queue
    order.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
        if (waiting_for[i] == 0) order.push_back(i);

    std::size_t last = n;  // the stage that ends last
    for (std::size_t k = 0; k < order.size(); ++k) {
        const std::size_t i = order[k];
        const std::int64_t end = s.start[i] + duration[i];  // final: everything before i is done
        if (last == n || end > s.finish) s.finish = end, last = i;
        for (const std::size_t j : next[i]) {
            if (held_by[j] == n || end > s.start[j]) s.start[j] = end, held_by[j] = i;
            if (--waiting_for[j] == 0) order.push_back(j);
        }
    }
    if (order.size() != n) throw std::invalid_argument("the dependencies contain a cycle");

    for (std::size_t i = last; i != n; i = held_by[i]) s.critical.push_back(static_cast<int>(i));
    std::reverse(s.critical.begin(), s.critical.end());
    return s;
}
