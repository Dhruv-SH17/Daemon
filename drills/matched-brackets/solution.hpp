#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

inline std::ptrdiff_t first_error(std::string_view text) {
    std::vector<char> expected;  // the closers we're waiting for, innermost last
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '(') expected.push_back(')');
        else if (c == '[') expected.push_back(']');
        else if (c == '{') expected.push_back('}');
        else if (c == ')' || c == ']' || c == '}') {
            if (expected.empty() || expected.back() != c) return static_cast<std::ptrdiff_t>(i);
            expected.pop_back();
        }
    }
    return expected.empty() ? -1 : static_cast<std::ptrdiff_t>(text.size());
}
