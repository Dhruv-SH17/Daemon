#pragma once
#include <cstddef>
#include <vector>

inline std::vector<double> expected_steps(const std::vector<std::vector<double>>& p,
                                          const std::vector<bool>& target) {
    std::vector<double> e(p.size(), 0.0);
    for (int round = 0; round < 1000; ++round) {
        for (std::size_t s = 0; s < p.size(); ++s) {
            if (target[s]) continue;
            double sum = 1;
            for (std::size_t t = 0; t < p.size(); ++t) sum += p[s][t] * e[t];
            e[s] = sum;
        }
    }
    return e;
}
