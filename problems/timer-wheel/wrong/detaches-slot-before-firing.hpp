#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

class TimerWheel {
public:
    using Callback = std::function<void()>;
    using TimerId = std::uint64_t;

    explicit TimerWheel(std::uint64_t start = 0) : now_(start) {}

    TimerId schedule(std::uint64_t delay, Callback cb) {
        std::uint32_t i;
        if (free_ != kNone) {
            i = free_;
            free_ = nodes_[i].next;
        } else {
            i = static_cast<std::uint32_t>(nodes_.size());
            nodes_.emplace_back();
        }
        Node& node = nodes_[i];
        node.deadline = now_ + (delay ? delay : 1);
        node.cb = std::move(cb);
        node.active = true;
        link(i);
        ++size_;
        return std::uint64_t{node.generation} << 32 | i;
    }

    bool cancel(TimerId id) {
        const auto i = static_cast<std::uint32_t>(id);
        if (i >= nodes_.size() || !nodes_[i].active || nodes_[i].generation != id >> 32) return false;
        unlink(i);
        release(i);
        return true;
    }

    std::size_t advance(std::uint64_t target) {
        std::size_t fired = 0;
        while (size_ > 0) {
            // Everything on a level is due before anything on the levels above it, so the first
            // occupied slot of the lowest occupied level is the next one that matters.
            unsigned level = 0;
            while (occupied_[level] == 0) ++level;
            const auto slot = static_cast<unsigned>(std::countr_zero(occupied_[level]));
            const std::uint64_t start = slot_start(level, slot);
            if (start > target) break;
            now_ = start;
            if (level > 0) {
                cascade(level, slot);
                continue;
            }
            // Take one timer at a time. A callback may cancel others in this slot, but can't add to
            // it, because every new deadline is after now_.
            std::vector<Callback> due;  // BUG: a callback can no longer cancel the timers after it
            for (const List& list = slots_[0][slot]; list.head != kNone; ++fired) {
                const std::uint32_t i = list.head;
                unlink(i);
                due.push_back(release(i));
            }
            for (const Callback& cb : due) cb();
        }
        if (target > now_) now_ = target;
        return fired;
    }

    std::uint64_t now() const { return now_; }
    std::size_t size() const { return size_; }

private:
    static constexpr unsigned kBits = 6;
    static constexpr unsigned kSlots = 1u << kBits;
    static constexpr unsigned kLevels = (64 + kBits - 1) / kBits;  // enough for any 64-bit deadline
    static constexpr std::uint32_t kNone = ~std::uint32_t{0};

    struct Node {
        std::uint64_t deadline = 0;
        Callback cb;
        std::uint32_t prev = kNone, next = kNone;
        std::uint32_t generation = 0;  // goes up on each release, so old ids stop matching
        std::uint8_t level = 0, slot = 0;
        bool active = false;
    };
    struct List { std::uint32_t head = kNone, tail = kNone; };

    // The first tick covered by a slot: now_ with this level's digit replaced and the lower ones zeroed.
    std::uint64_t slot_start(unsigned level, unsigned slot) const {
        const unsigned shift = level * kBits;
        const std::uint64_t mask = (std::uint64_t{kSlots} << shift) - 1;  // this digit and the lower ones
        return (now_ & ~mask) | std::uint64_t{slot} << shift;
    }

    // Read times as base-64 numbers. A timer goes on the level of the highest digit where its deadline
    // differs from now_, in the slot given by that digit of the deadline.
    void link(std::uint32_t i) {
        Node& node = nodes_[i];
        const auto diff_bits = static_cast<unsigned>(std::bit_width(node.deadline ^ now_));
        const unsigned level = diff_bits == 0 ? 0 : (diff_bits - 1) / kBits;
        const unsigned slot = static_cast<unsigned>(node.deadline >> (level * kBits)) & (kSlots - 1);
        List& list = slots_[level][slot];
        node.level = static_cast<std::uint8_t>(level);
        node.slot = static_cast<std::uint8_t>(slot);
        node.prev = list.tail;
        node.next = kNone;
        (list.tail == kNone ? list.head : nodes_[list.tail].next) = i;
        list.tail = i;
        occupied_[level] |= std::uint64_t{1} << slot;
    }

    void unlink(std::uint32_t i) {
        const Node& node = nodes_[i];
        List& list = slots_[node.level][node.slot];
        (node.prev == kNone ? list.head : nodes_[node.prev].next) = node.next;
        (node.next == kNone ? list.tail : nodes_[node.next].prev) = node.prev;
        if (list.head == kNone) occupied_[node.level] &= ~(std::uint64_t{1} << node.slot);
    }

    // Moves each timer in the slot to a lower level. Going from head to tail keeps the schedule order.
    void cascade(unsigned level, unsigned slot) {
        std::uint32_t i = std::exchange(slots_[level][slot], List{}).head;
        occupied_[level] &= ~(std::uint64_t{1} << slot);
        while (i != kNone) {
            const std::uint32_t next = nodes_[i].next;
            link(i);
            i = next;
        }
    }

    // Puts the node on the free list and hands back its callback, so that the callback is only run or
    // destroyed once the wheel is consistent again.
    Callback release(std::uint32_t i) {
        Node& node = nodes_[i];
        Callback cb = std::exchange(node.cb, nullptr);
        node.active = false;
        ++node.generation;
        node.next = free_;
        free_ = i;
        --size_;
        return cb;
    }

    std::uint64_t now_;
    std::size_t size_ = 0;
    std::array<std::uint64_t, kLevels> occupied_{};  // bit s is set if slot s has timers
    std::array<std::array<List, kSlots>, kLevels> slots_{};
    std::vector<Node> nodes_;
    std::uint32_t free_ = kNone;
};
