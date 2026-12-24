#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

class SpreadNetwork {
public:
    explicit SpreadNetwork(std::size_t contracts) { (void)contracts; }  // TODO

    bool quote(std::size_t a, std::size_t b, std::int64_t diff) {
        (void)a, (void)b, (void)diff;  // TODO
        return false;
    }

    std::optional<std::int64_t> spread(std::size_t a, std::size_t b) {
        (void)a, (void)b;  // TODO
        return std::nullopt;
    }
};
