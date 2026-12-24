#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>

enum class Status { Live, Filled, Cancelled };

class LiveOrder {
public:
    explicit LiveOrder(std::uint32_t qty) {
        (void)qty;  // TODO
    }

    // Returns how much was filled.
    std::uint32_t fill(std::uint32_t qty) {
        (void)qty;  // TODO
        return 0;
    }

    // Returns how much was cancelled.
    std::uint32_t cancel() {
        return 0;  // TODO
    }

    Status status() const {
        return Status::Live;  // TODO
    }

    std::uint32_t remaining() const {
        return 0;  // TODO
    }
};
