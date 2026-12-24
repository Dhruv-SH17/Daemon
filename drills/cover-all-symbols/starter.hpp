#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct Stretch {
    std::size_t first;
    std::size_t length;
    bool operator==(const Stretch&) const = default;
};

inline Stretch cover(const std::vector<std::string>& tape, const std::vector<std::string>& basket) {
    (void)tape, (void)basket;  // TODO
    return {0, 0};
}
