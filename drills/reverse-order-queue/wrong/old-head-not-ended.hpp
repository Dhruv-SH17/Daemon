#pragma once
struct Node {
    int id;
    Node* next;
};

inline Node* reverse(Node* head) {
    if (!head) return nullptr;
    Node* prev = head;
    for (Node* p = head->next; p;) {
        Node* next = p->next;
        p->next = prev;
        prev = p;
        p = next;
    }
    return prev;  // BUG: the old head still points at the second node
}
