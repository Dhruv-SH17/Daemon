#pragma once
struct Node {
    int id;
    Node* next;
};

inline Node* loop_start(Node* head) {
    Node *slow = head, *fast = head;
    do {
        if (!fast || !fast->next) return nullptr;  // the list ends
        slow = slow->next;
        fast = fast->next->next;
    } while (slow != fast);
    // They met inside the loop. The head and the meeting point are now equally far from its start.
    for (slow = head; slow != fast; slow = slow->next) fast = fast->next;
    return slow;
}
