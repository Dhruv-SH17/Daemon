#pragma once
#include <atomic>
#include <cstdint>

struct Node {
    int value = 0;
    std::atomic<Node*> next{nullptr};
};

inline constexpr std::uint64_t kPointerBits = (std::uint64_t{1} << 48) - 1;

inline std::uint64_t pack(Node* p, std::uint16_t version) {
    return reinterpret_cast<std::uint64_t>(p) | std::uint64_t{version} << 48;
}

inline Node* pointer(std::uint64_t word) { return reinterpret_cast<Node*>(word & kPointerBits); }

inline std::uint16_t version(std::uint64_t word) { return static_cast<std::uint16_t>(word >> 48); }

// Replaces the pointer with p, and adds 1 to the version, if head still equals expected.
inline bool swing(std::atomic<std::uint64_t>& head, std::uint64_t expected, Node* p) {
    const auto next_version = static_cast<std::uint16_t>(version(expected) + 1);
    return head.compare_exchange_strong(expected, pack(p, next_version), std::memory_order_acq_rel,
                                        std::memory_order_relaxed);
}

inline void push(std::atomic<std::uint64_t>& head, Node* node) {
    std::uint64_t seen;
    do {
        seen = head.load(std::memory_order_relaxed);
        node->next.store(pointer(seen), std::memory_order_relaxed);
    } while (!head.compare_exchange_weak(seen, pack(node, version(seen)), std::memory_order_release));
}

inline Node* pop(std::atomic<std::uint64_t>& head) {
    for (;;) {
        const std::uint64_t seen = head.load(std::memory_order_acquire);
        Node* top = pointer(seen);
        if (!top) return nullptr;
        // Another thread may have popped top already, so this can be stale. Then swing fails.
        Node* next = top->next.load(std::memory_order_relaxed);
        if (swing(head, seen, next)) return top;
    }
}
