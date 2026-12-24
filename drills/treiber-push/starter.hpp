#pragma once
#include <atomic>

struct Node {
    int value = 0;
    Node* next = nullptr;
};

inline void push(std::atomic<Node*>& head, Node* node) {
    (void)head, (void)node;  // TODO
}

inline void push_chain(std::atomic<Node*>& head, Node* first, Node* last) {
    (void)head, (void)first, (void)last;  // TODO
}
