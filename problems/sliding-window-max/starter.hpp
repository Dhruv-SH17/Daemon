#pragma once
#include <cstdint>
#include <optional>
#include <stdexcept>

class RollingHighLow {
public:
    // Throws std::invalid_argument if window <= 0.
    explicit RollingHighLow(std::int64_t window) {
        // TODO
        (void)window;
    }

    // Records a trade. Throws std::invalid_argument if ts is before the current time.
    void add(std::int64_t ts, std::int64_t price) {
        // TODO
        (void)ts;
        (void)price;
    }

    // Moves time forward without a trade. Throws std::invalid_argument if now is before the current time.
    void advance(std::int64_t now) {
        // TODO
        (void)now;
    }

    // Highest price in the window, or nullopt if the window is empty.
    std::optional<std::int64_t> high() const {
        // TODO
        return std::nullopt;
    }

    // Lowest price in the window, or nullopt if the window is empty.
    std::optional<std::int64_t> low() const {
        // TODO
        return std::nullopt;
    }

private:
    // TODO
};
