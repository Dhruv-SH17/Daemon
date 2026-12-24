#pragma once
#include <cstddef>
#include <queue>
#include <string>
#include <vector>

struct Pos {
    int row;
    int col;
    bool operator==(const Pos&) const = default;
};

inline int fewest_steps(const std::vector<std::string>& floor, Pos from, Pos to) {
    const int rows = static_cast<int>(floor.size()), cols = static_cast<int>(floor[0].size());
    std::vector<int> dist(floor.size() * floor[0].size(), -1);  // -1 means not reached yet
    const auto at = [&](Pos p) -> int& { return dist[static_cast<std::size_t>(p.row) * floor[0].size() + static_cast<std::size_t>(p.col)]; };
    std::vector<bool> done(dist.size());
    const auto index = [&](Pos p) { return static_cast<std::size_t>(p.row) * floor[0].size() + static_cast<std::size_t>(p.col); };
    std::queue<Pos> queue;
    at(from) = 0;
    queue.push(from);
    while (!queue.empty()) {
        const Pos p = queue.front();
        queue.pop();
        done[index(p)] = true;  // BUG: too late, and copies are never skipped
        if (p == to) return at(p);
        for (const Pos step : {Pos{1, 0}, Pos{-1, 0}, Pos{0, 1}, Pos{0, -1}}) {
            const Pos q{p.row + step.row, p.col + step.col};
            if (q.row < 0 || q.row >= rows || q.col < 0 || q.col >= cols) continue;
            if (floor[static_cast<std::size_t>(q.row)][static_cast<std::size_t>(q.col)] == '#' || done[index(q)]) continue;
            at(q) = at(p) + 1;
            queue.push(q);
        }
    }
    return -1;
}
