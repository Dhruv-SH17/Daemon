#pragma once
#include <cstdint>
#include <vector>

struct Link {
    int from;
    int to;
    std::int64_t latency;
};

inline std::vector<std::int64_t> fastest_from(int n, const std::vector<Link>& links, int source) {
    (void)n, (void)links, (void)source;  // TODO
    return {};
}
