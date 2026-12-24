#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

inline std::optional<std::pair<std::size_t, std::size_t>> first_offset(const std::vector<std::int64_t>& qty) {
    for (std::size_t j = 0; j < qty.size(); ++j)
        for (std::size_t i = j; i-- > 0;)
            if (qty[i] + qty[j] == 0) return std::pair{i, j};
    return std::nullopt;
}
