#pragma once
#include <cstddef>
#include <string_view>

inline std::ptrdiff_t first_error(std::string_view text) {
    long depth = 0;  // BUG: ignores which kind of bracket is open
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '(' || c == '[' || c == '{') ++depth;
        else if ((c == ')' || c == ']' || c == '}') && --depth < 0) return static_cast<std::ptrdiff_t>(i);
    }
    return depth == 0 ? -1 : static_cast<std::ptrdiff_t>(text.size());
}
