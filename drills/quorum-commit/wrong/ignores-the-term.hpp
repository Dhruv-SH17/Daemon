#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <vector>

inline std::uint64_t advance_commit(const std::vector<std::uint64_t>& match,
                                    const std::vector<std::uint64_t>& log_terms,
                                    std::uint64_t current_term,
                                    std::uint64_t commit) {
    std::vector<std::uint64_t> sorted = match;
    std::sort(sorted.begin(), sorted.end(), std::greater<>());
    const std::uint64_t n = sorted[sorted.size() / 2];  // size/2 + 1 nodes have reached this
    (void)log_terms, (void)current_term;
    if (n <= commit) return commit;
    return n;
}
