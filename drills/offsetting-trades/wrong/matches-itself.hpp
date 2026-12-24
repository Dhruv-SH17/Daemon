#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

inline std::optional<std::pair<std::size_t, std::size_t>> first_offset(const std::vector<std::int64_t>& qty) {
    std::unordered_map<std::int64_t, std::size_t> last_seen;  // quantity -> its latest index
    last_seen.reserve(qty.size());
    for (std::size_t j = 0; j < qty.size(); ++j) {
        last_seen[qty[j]] = j;  // BUG: a zero finds itself
        if (auto it = last_seen.find(-qty[j]); it != last_seen.end()) return std::pair{it->second, j};
    }
    return std::nullopt;
}
