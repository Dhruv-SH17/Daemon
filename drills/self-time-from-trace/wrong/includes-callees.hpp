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
    std::vector<std::int64_t> open;
    for (const Event& e : trace) {
        if (e.enter) {
            open.push_back(e.time);
        } else {
            self[static_cast<std::size_t>(e.function)] += e.time - open.back();
            open.pop_back();
        }
    }
    return self;
}
