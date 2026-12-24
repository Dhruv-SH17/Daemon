#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Event {
    int function;
    bool enter;
    std::int64_t time;
};

inline std::vector<std::int64_t> self_times(int n, const std::vector<Event>& trace) {
    std::vector<std::int64_t> self(static_cast<std::size_t>(n));
    std::vector<int> open;
    std::int64_t last = 0;
    for (const Event& e : trace) {
        // Whatever was on top has been running since the last event.
        if (!open.empty() && !e.enter) self[static_cast<std::size_t>(open.back())] += e.time - last;
        last = e.time;
        if (e.enter) open.push_back(e.function);
        else open.pop_back();
    }
    return self;
}
