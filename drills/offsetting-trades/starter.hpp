#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

inline std::optional<std::pair<std::size_t, std::size_t>> first_offset(const std::vector<std::int64_t>& qty) {
    (void)qty;  // TODO
    return std::nullopt;
}
