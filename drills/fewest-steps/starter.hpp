#pragma once
#include <string>
#include <vector>

struct Pos {
    int row;
    int col;
    bool operator==(const Pos&) const = default;
};

inline int fewest_steps(const std::vector<std::string>& floor, Pos from, Pos to) {
    (void)floor, (void)from, (void)to;  // TODO
    return -2;
}
