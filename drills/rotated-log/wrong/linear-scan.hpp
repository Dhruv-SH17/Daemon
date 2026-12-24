#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::ptrdiff_t find_seq(const std::vector<std::uint64_t>& dump, std::uint64_t seq) {
    for (std::size_t i = 0; i < dump.size(); ++i)
        if (dump[i] == seq) return static_cast<std::ptrdiff_t>(i);
    return -1;
}
