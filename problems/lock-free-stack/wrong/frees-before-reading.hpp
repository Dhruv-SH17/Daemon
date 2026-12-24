#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>

template <class T, std::size_t Capacity>
class LockFreeStack {
    static_assert(Capacity >= 1 && Capacity < 0xffffffff, "indices must fit in 32 bits");
    static constexpr std::uint32_t kNull = 0xffffffff;

    struct Node {
        T value{};
        // Atomic because a slow pop may read it while the node's new owner writes it.
        std::atomic<std::uint32_t> next{kNull};
    };

    // A Treiber stack of node indices. The head packs a version tag (high half) and an index (low half).
    // Every change adds 1 to the tag, so a CAS fails if the head changed and then changed back.
    struct IndexStack {
        std::atomic<std::uint64_t> head{kNull};
    };

    static constexpr std::uint32_t index_of(std::uint64_t head) { return static_cast<std::uint32_t>(head); }
    static constexpr std::uint64_t successor(std::uint64_t old, std::uint32_t index) {
        return ((old >> 32) + 1) << 32 | index;
    }

public:
    LockFreeStack() {
        for (std::uint32_t i = 0; i < Capacity; ++i) push_node(free_, i);
    }
    LockFreeStack(const LockFreeStack&) = delete;
    LockFreeStack& operator=(const LockFreeStack&) = delete;

    bool try_push(const T& value) {
        const std::uint32_t node = pop_node(free_);
        if (node == kNull) return false;
        nodes_[node].value = value;  // the node belongs to this thread until it's pushed
        push_node(items_, node);
        return true;
    }

    bool try_pop(T& out) {
        const std::uint32_t node = pop_node(items_);
        if (node == kNull) return false;
        push_node(free_, node);  // BUG: another thread can reuse the node before we read it
        out = nodes_[node].value;
        return true;
    }

private:
    void push_node(IndexStack& stack, std::uint32_t node) {
        std::uint64_t old = stack.head.load(std::memory_order_relaxed);
        do {
            nodes_[node].next.store(index_of(old), std::memory_order_relaxed);
        } while (!stack.head.compare_exchange_weak(old, successor(old, node),
                                                   std::memory_order_release,  // publish the value and next
                                                   std::memory_order_relaxed));
    }

    std::uint32_t pop_node(IndexStack& stack) {
        std::uint64_t old = stack.head.load(std::memory_order_acquire);  // see the node's value and next
        while (index_of(old) != kNull) {
            // May be out of date if another thread takes this node, but then the CAS fails.
            const std::uint32_t next = nodes_[index_of(old)].next.load(std::memory_order_relaxed);
            if (stack.head.compare_exchange_weak(old, successor(old, next), std::memory_order_acquire,
                                                 std::memory_order_acquire))
                return index_of(old);
        }
        return kNull;
    }

    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
    alignas(64) IndexStack items_;
    alignas(64) IndexStack free_;
    alignas(64) Node nodes_[Capacity];
};
