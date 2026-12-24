#pragma once
#include <algorithm>
#include <string_view>

inline int edit_distance(std::string_view a, std::string_view b) {
    if (a.empty() || b.empty()) return static_cast<int>(a.size() + b.size());
    if (a[0] == b[0]) return edit_distance(a.substr(1), b.substr(1));
    return 1 + std::min({edit_distance(a.substr(1), b.substr(1)), edit_distance(a.substr(1), b), edit_distance(a, b.substr(1))});
}
