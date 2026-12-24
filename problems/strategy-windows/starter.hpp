#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Window {
    std::int64_t start;
    std::int64_t end;
    std::int64_t profit;
};

struct Plan {
    std::int64_t profit;
    std::vector<std::size_t> chosen;  // indices into the input, in time order
};

inline Plan best_plan(const std::vector<Window>& windows, std::int64_t gap) {
    (void)windows, (void)gap;  // TODO
    return {-1, {}};
}
