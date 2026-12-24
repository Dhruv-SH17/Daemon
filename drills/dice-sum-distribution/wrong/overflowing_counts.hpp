#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

inline std::vector<double> sum_distribution(int dice, int sides) {
    std::vector<unsigned long long> now{1};
    unsigned long long outcomes = 1;  // no dice: the total is 0
    const auto faces = static_cast<std::size_t>(sides);
    for (int d = 0; d < dice; ++d) {
        std::vector<unsigned long long> next(now.size() + faces, 0);
        outcomes *= static_cast<unsigned long long>(sides);
        for (std::size_t s = 0; s < now.size(); ++s)
            for (std::size_t face = 1; face <= faces; ++face)
                next[s + face] += now[s];
        now = std::move(next);
    }
    std::vector<double> p;
    for (auto c : now) p.push_back(static_cast<double>(c) / static_cast<double>(outcomes));
    return p;
}

inline double chance_at_least(int dice, int sides, int total) {
    const std::vector<double> p = sum_distribution(dice, sides);
    double sum = 0;
    for (std::size_t s = static_cast<std::size_t>(std::max(total, 0)); s < p.size(); ++s) sum += p[s];
    return sum;
}
