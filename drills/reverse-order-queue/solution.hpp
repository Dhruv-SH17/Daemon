#pragma once
struct Node {
    int id;
    Node* next;
};

inline Node* reverse(Node* head) {
    Node* reversed = nullptr;  // the part already done
    while (head) {
        Node* next = head->next;  // save it before it's overwritten
        head->next = reversed;
        reversed = head;
        head = next;
    }
    return reversed;
}
