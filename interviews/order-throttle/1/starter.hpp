#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

class Throttle {
public:
    Throttle(std::size_t limit, std::int64_t window) { (void)limit, (void)window; }  // TODO

    void push(std::uint64_t order) { (void)order; }  // TODO

    // The order to send now, or nothing if none is waiting or the limit doesn't allow it yet.
    std::optional<std::uint64_t> next(std::int64_t now) {
        (void)now;
        return std::nullopt;  // TODO
    }

    std::size_t waiting() const { return 0; }  // TODO
};
