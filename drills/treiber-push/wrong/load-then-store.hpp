#pragma once
#include <atomic>

struct Node {
    int value = 0;
    Node* next = nullptr;
};

inline void push_chain(std::atomic<Node*>& head, Node* first, Node* last) {
    Node* seen = head.load(std::memory_order_relaxed);
    last->next = seen;
    head.store(first, std::memory_order_release);
}

inline void push(std::atomic<Node*>& head, Node* node) { push_chain(head, node, node); }
