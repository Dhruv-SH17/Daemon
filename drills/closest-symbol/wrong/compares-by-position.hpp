#pragma once
#include <algorithm>
#include <string_view>

inline int edit_distance(std::string_view a, std::string_view b) {
    int edits = static_cast<int>(std::max(a.size(), b.size()) - std::min(a.size(), b.size()));
    for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i) edits += a[i] != b[i];
    return edits;
}
