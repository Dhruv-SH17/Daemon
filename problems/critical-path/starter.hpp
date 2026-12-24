#pragma once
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
    (void)duration, (void)deps;  // TODO
    return {-1, {}, {}};
}
