#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Blocks are handed out one after another. When the end is reached, those still held slide down over the gaps.
class Memory {
public:
    using Handle = std::uint64_t;  // the slot's generation in the high half, its number in the low half

    Memory() = default;
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    Handle allocate(std::size_t size) {
        if (size > capacity) return 0;
        const auto need = static_cast<std::uint32_t>((size + 15) / 16 * 16);
        if (need > capacity - held_) return 0;  // not enough even without gaps
        const auto slot = std::ranges::find(slots_, 0u, &Slot::length);
        if (slot == slots_.end()) return 0;
        if (need > capacity - top_) close_gaps();
        *slot = {top_, need, slot->generation + 1};
        top_ += need;
        held_ += need;
        return Handle{slot->generation} << 32 | static_cast<Handle>(slot - slots_.begin());
    }

    void* get(Handle h) {
        const Slot* slot = find(h);
        return slot ? buffer_ + slot->at : nullptr;
    }

    bool release(Handle h) {
        Slot* slot = find(h);
        if (!slot) return false;
        held_ -= slot->length;
        slot->length = 0;
        return true;
    }

private:
    struct Slot {
        std::uint32_t at = 0;
        std::uint32_t length = 0;      // 0 when the slot is free
        std::uint32_t generation = 0;  // goes up each time the slot is used, so it's never 0 in a handle
    };
    static constexpr std::uint32_t capacity = 4096;

    Slot* find(Handle h) {
        const auto number = static_cast<std::uint32_t>(h);
        if (number >= slots_.size()) return nullptr;
        Slot& slot = slots_[number];
        return slot.length != 0 && slot.generation == h >> 32 ? &slot : nullptr;
    }

    void close_gaps() {
        std::array<Slot*, 128> order;
        std::size_t n = 0;
        for (Slot& slot : slots_)
            if (slot.length) order[n++] = &slot;
        // Lowest first, so that each block moves into space that has already been dealt with.
        std::sort(order.begin(), order.begin() + n, [](const Slot* a, const Slot* b) { return a->at < b->at; });
        top_ = 0;
        for (std::size_t i = 0; i < n; ++i) {
            std::memmove(buffer_ + top_, buffer_ + order[i]->at, order[i]->length);  // the two places can overlap
            order[i]->at = top_;
            top_ += order[i]->length;
        }
    }

    alignas(16) unsigned char buffer_[capacity];
    std::array<Slot, 128> slots_{};
    std::uint32_t top_ = 0;   // everything from here on is free
    std::uint32_t held_ = 0;  // bytes in blocks that are held
};
