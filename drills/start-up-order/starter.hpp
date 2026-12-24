#pragma once
#include <vector>

struct Dependency { int before, after; };

inline std::vector<int> start_order(int n, const std::vector<Dependency>& deps) {
    (void)n, (void)deps;  // TODO
    return {};
}
