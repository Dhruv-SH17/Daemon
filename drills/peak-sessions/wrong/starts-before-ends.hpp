#pragma once
#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

struct Session { std::int64_t start, end; };

struct Peak {
    int count;
    std::int64_t time;
    bool operator==(const Peak&) const = default;
};

inline Peak peak_sessions(const std::vector<Session>& sessions) {
    std::vector<std::pair<std::int64_t, int>> events;  // time, then -1 for an end or +1 for a start
    events.reserve(sessions.size() * 2);
    for (const Session& s : sessions) {
        events.emplace_back(s.start, 0);
        events.emplace_back(s.end, 1);
    }
    std::sort(events.begin(), events.end());  // at equal times, -1 sorts before +1
    Peak best{0, 0};
    int open = 0;
    for (const auto& [time, change] : events) {
        open += change == 0 ? 1 : -1;
        if (open > best.count) best = {open, time};
    }
    return best;
}
