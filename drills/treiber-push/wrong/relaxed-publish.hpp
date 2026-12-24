#pragma once
#include <atomic>

struct Node {
    int value = 0;
    Node* next = nullptr;
};

inline void push_chain(std::atomic<Node*>& head, Node* first, Node* last) {
    Node* seen = head.load(std::memory_order_relaxed);
    do {
        last->next = seen;  // again after each failure, because the head has moved
    } while (!head.compare_exchange_weak(seen, first, std::memory_order_relaxed, std::memory_order_relaxed));
}

inline void push(std::atomic<Node*>& head, Node* node) { push_chain(head, node, node); }
