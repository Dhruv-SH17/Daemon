#pragma once
#include <cstdint>
#include <optional>
#include <vector>

struct Link {
    int from;
    int to;
    std::int64_t latency;
    int fee;
};

struct Route {
    std::int64_t latency;
    int fee;
    bool operator==(const Route&) const = default;
};

inline std::optional<Route> best_route(int n, const std::vector<Link>& links, int source, int target, int budget) {
    (void)n, (void)links, (void)source, (void)target, (void)budget;  // TODO
    return Route{-1, -1};
}
