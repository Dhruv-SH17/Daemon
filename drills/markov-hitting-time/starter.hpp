#pragma once
#include <vector>

inline std::vector<double> expected_steps(const std::vector<std::vector<double>>& p,
                                          const std::vector<bool>& target) {
    (void)target;
    return std::vector<double>(p.size(), 0.0);  // TODO
}
