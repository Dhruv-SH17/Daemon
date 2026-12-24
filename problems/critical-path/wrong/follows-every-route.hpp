#pragma once
#include <algorithm>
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

struct Walk {
    const std::vector<std::int64_t>& duration;
    std::vector<std::vector<int>> before;
    std::int64_t start(int i, std::size_t depth) const {
        if (depth > duration.size()) throw std::invalid_argument("cycle");
        std::int64_t t = 0;
        for (const int b : before[static_cast<std::size_t>(i)]) t = std::max(t, start(b, depth + 1) + duration[static_cast<std::size_t>(b)]);
        return t;
    }
};

inline Schedule plan(const std::vector<std::int64_t>& duration, const std::vector<Dependency>& deps) {
    Walk w{duration, std::vector<std::vector<int>>(duration.size())};
    for (const auto& d : deps) w.before[static_cast<std::size_t>(d.after)].push_back(d.before);
    Schedule s{0, {}, {}};
    int last = -1;
    for (int i = 0; i < static_cast<int>(duration.size()); ++i) {
        s.start.push_back(w.start(i, 1));
        if (last < 0 || s.start.back() + duration[static_cast<std::size_t>(i)] > s.finish) s.finish = s.start.back() + duration[static_cast<std::size_t>(i)], last = i;
    }
    while (last >= 0) {
        s.critical.push_back(last);
        int from = -1;
        for (const int b : w.before[static_cast<std::size_t>(last)])
            if (s.start[static_cast<std::size_t>(b)] + duration[static_cast<std::size_t>(b)] == s.start[static_cast<std::size_t>(last)]) from = b;
        last = from;
    }
    std::reverse(s.critical.begin(), s.critical.end());
    return s;
}
