#pragma once
struct Node {
    int id;
    Node* next;
};

inline Node* reverse(Node* head) {
    Node* reversed = nullptr;  // the part already done
    while (head) {
        head->next = reversed;
        reversed = head;
        head = nullptr;
    }
    return reversed;
}
