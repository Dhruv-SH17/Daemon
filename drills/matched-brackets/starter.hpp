#pragma once
#include <cstddef>
#include <string_view>

inline std::ptrdiff_t first_error(std::string_view text) {
    (void)text;  // TODO
    return -2;
}
