#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>

enum class Status { Live, Filled, Cancelled };

class LiveOrder {
public:
    explicit LiveOrder(std::uint32_t qty) : left_(qty) {}

    std::uint32_t fill(std::uint32_t qty) {
        if (cancelled_.load()) return 0;
        std::uint32_t seen = left_.load();
        while (seen != 0) {
            const std::uint32_t take = std::min(seen, qty);
            if (left_.compare_exchange_weak(seen, seen - take)) return take;
        }
        return 0;
    }

    std::uint32_t cancel() {
        if (left_.load() == 0 || cancelled_.exchange(true)) return 0;
        return left_.load();
    }

    Status status() const {
        return cancelled_.load() ? Status::Cancelled : left_.load() == 0 ? Status::Filled : Status::Live;
    }

    std::uint32_t remaining() const { return cancelled_.load() ? 0 : left_.load(); }

private:
    std::atomic<std::uint32_t> left_;
    std::atomic<bool> cancelled_{false};
};
