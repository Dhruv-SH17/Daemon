#pragma once
#include <atomic>
#include <cstdint>

struct Node {
    int value = 0;
    std::atomic<Node*> next{nullptr};
};

inline std::uint64_t pack(Node* p, std::uint16_t version) {
    (void)p, (void)version;  // TODO
    return 0;
}

inline Node* pointer(std::uint64_t word) {
    (void)word;  // TODO
    return nullptr;
}

inline std::uint16_t version(std::uint64_t word) {
    (void)word;  // TODO
    return 0;
}

inline bool swing(std::atomic<std::uint64_t>& head, std::uint64_t expected, Node* p) {
    (void)head, (void)expected, (void)p;  // TODO
    return false;
}

inline void push(std::atomic<std::uint64_t>& head, Node* node) {
    (void)head, (void)node;  // TODO
}

inline Node* pop(std::atomic<std::uint64_t>& head) {
    (void)head;  // TODO
    return nullptr;
}
