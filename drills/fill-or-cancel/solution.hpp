#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>

enum class Status { Live, Filled, Cancelled };

class LiveOrder {
public:
    explicit LiveOrder(std::uint32_t qty) : state_(qty) {}

    // Returns how much was filled.
    std::uint32_t fill(std::uint32_t qty) {
        std::uint32_t seen = state_.load(std::memory_order_relaxed);
        while (seen != 0 && seen != kCancelled) {
            const std::uint32_t take = std::min(seen, qty);
            // On failure `seen` is refreshed, so the loop decides again.
            if (state_.compare_exchange_weak(seen, seen - take, std::memory_order_relaxed)) return take;
        }
        return 0;
    }

    // Returns how much was cancelled.
    std::uint32_t cancel() {
        std::uint32_t seen = state_.load(std::memory_order_relaxed);
        while (seen != 0 && seen != kCancelled) {
            if (state_.compare_exchange_weak(seen, kCancelled, std::memory_order_relaxed)) return seen;
        }
        return 0;
    }

    Status status() const {
        const std::uint32_t seen = state_.load(std::memory_order_relaxed);
        return seen == 0 ? Status::Filled : seen == kCancelled ? Status::Cancelled : Status::Live;
    }

    std::uint32_t remaining() const {
        const std::uint32_t seen = state_.load(std::memory_order_relaxed);
        return seen == kCancelled ? 0 : seen;
    }

private:
    // 0 is filled, kCancelled is cancelled, and anything else is the quantity still live.
    static constexpr std::uint32_t kCancelled = 1u << 31;
    std::atomic<std::uint32_t> state_;
};
