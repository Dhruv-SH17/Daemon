#pragma once
#include <algorithm>
#include <atomic>
#include <utility>
#include <vector>

template <class T>
class Inbox {
public:
    Inbox() = default;
    Inbox(const Inbox&) = delete;
    Inbox& operator=(const Inbox&) = delete;

    ~Inbox() { drain(); }

    // Any thread.
    void post(T value) {
        Node* node = new Node{std::move(value), head_.load(std::memory_order_relaxed)};
        // A failure writes the current head into node->next, ready for the next attempt.
        while (!head_.compare_exchange_weak(node->next, node, std::memory_order_release, std::memory_order_relaxed)) {
        }
    }

    // Consumer thread only.
    std::vector<T> drain() {
        // After this, no other thread can reach these nodes. Pairs with the release in post.
        Node* node = head_.load(std::memory_order_acquire);
        head_.store(nullptr, std::memory_order_relaxed);
        std::vector<T> out;
        while (node) {
            out.push_back(std::move(node->value));
            delete std::exchange(node, node->next);
        }
        std::reverse(out.begin(), out.end());  // the list is newest first
        return out;
    }

private:
    struct Node {
        T value;
        Node* next;
    };
    std::atomic<Node*> head_{nullptr};
};
