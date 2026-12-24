#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>

template <class T, std::size_t Capacity>
class MpmcQueue {
    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");
    static constexpr std::size_t kMask = Capacity - 1;
    static constexpr std::size_t kCacheLine = 64;

    // For position p, which uses slot p & kMask, the slot's sequence number means:
    //   seq == p             empty, waiting for the producer that claims p
    //   seq == p + 1         full, waiting for the consumer that claims p
    //   seq == p + Capacity  empty again, waiting for the producer one lap later
    struct Slot {
        std::atomic<std::size_t> seq;
        T value{};
    };

public:
    MpmcQueue() {
        for (std::size_t i = 0; i < Capacity; ++i) slots_[i].seq.store(i, std::memory_order_relaxed);
    }
    MpmcQueue(const MpmcQueue&) = delete;
    MpmcQueue& operator=(const MpmcQueue&) = delete;

    bool try_push(const T& value) {
        std::size_t pos = tail_.load(std::memory_order_relaxed);
        for (;;) {
            Slot& slot = slots_[pos & kMask];
            const std::size_t seq = slot.seq.load(std::memory_order_acquire);  // see the last consumer finish
            const auto diff = static_cast<std::ptrdiff_t>(seq - pos);
            if (diff == 0) {
                if (tail_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    slot.value = value;
                    slot.seq.store(pos + 1, std::memory_order_release);  // publish the value
                    return true;
                }
            } else if (diff < 0) {
                return false;  // still holds an item from the previous lap
            } else {
                pos = tail_.load(std::memory_order_relaxed);  // another producer took pos
            }
        }
    }

    bool try_pop(T& out) {
        std::size_t pos = head_.load(std::memory_order_relaxed);
        for (;;) {
            Slot& slot = slots_[pos & kMask];
            const std::size_t seq = slot.seq.load(std::memory_order_acquire);  // see the producer's value
            const auto diff = static_cast<std::ptrdiff_t>(seq - (pos + 1));
            if (diff == 0) {
                if (head_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    out = std::move(slot.value);
                    slot.seq.store(pos + Capacity, std::memory_order_relaxed);  // BUG: the next producer can overwrite the value while we read it
                    return true;
                }
            } else if (diff < 0) {
                return false;  // nothing published here yet
            } else {
                pos = head_.load(std::memory_order_relaxed);  // another consumer took pos
            }
        }
    }

private:
    alignas(kCacheLine) std::atomic<std::size_t> tail_{0};  // next position to push, shared by producers
    alignas(kCacheLine) std::atomic<std::size_t> head_{0};  // next position to pop, shared by consumers
    alignas(kCacheLine) Slot slots_[Capacity];
};
