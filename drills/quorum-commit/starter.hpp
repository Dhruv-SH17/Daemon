#pragma once
#include <cstdint>
#include <vector>

inline std::uint64_t advance_commit(const std::vector<std::uint64_t>& match,
                                    const std::vector<std::uint64_t>& log_terms,
                                    std::uint64_t current_term,
                                    std::uint64_t commit) {
    (void)match, (void)log_terms, (void)current_term, (void)commit;  // TODO
    return 0;
}
