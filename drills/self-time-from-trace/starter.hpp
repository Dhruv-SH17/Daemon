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
    (void)trace;  // TODO
    return std::vector<std::int64_t>(static_cast<std::size_t>(n));
}
