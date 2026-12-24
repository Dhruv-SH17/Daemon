#pragma once
#include <cstddef>
#include <cstdint>

struct Order {
    std::uint64_t id = 0;
    std::uint32_t qty = 0;
    Order* prev = nullptr;
    Order* next = nullptr;
};

class LevelQueue {
public:
    void push_back(Order& o) {
        o.prev = tail_;
        o.next = nullptr;
        (tail_ ? tail_->next : head_) = &o;
        tail_ = &o;
        total_ += o.qty;
        ++size_;
    }

    void remove(Order& o) {
        (o.prev ? o.prev->next : head_) = o.next;
        (o.next ? o.next->prev : tail_) = o.prev;
        o.prev = o.next = nullptr;
        total_ -= o.qty;
        --size_;
    }

    void reduce(Order& o, std::uint32_t by) {
        o.qty -= by;
        total_ -= by;
    }

    Order* front() const { return head_; }
    std::uint64_t total_qty() const { return total_; }
    std::size_t size() const { return size_; }

private:
    Order* head_ = nullptr;
    Order* tail_ = nullptr;
    std::uint64_t total_ = 0;
    std::size_t size_ = 0;
};
