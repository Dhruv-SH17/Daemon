#pragma once
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

template <class T, class Less = std::less<T>>
class MinHeap {
public:
    MinHeap() = default;
    explicit MinHeap(std::vector<T> items) : items_(std::move(items)) {
        // Leaves are already heaps, so start at the last item that has a child.
        for (std::size_t i = items_.size() / 2; i-- > 0;) sift_down(i);
    }

    void push(T item) {
        items_.push_back(std::move(item));
        sift_up(items_.size() - 1);
    }

    const T& top() const { return items_.front(); }

    T pop() {
        std::swap(items_.front(), items_.back());
        T out = std::move(items_.back());
        items_.pop_back();
        if (!items_.empty()) sift_down(0);
        return out;
    }

    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

private:
    void sift_up(std::size_t i) {
        while (i > 0) {
            const std::size_t parent = (i - 1) / 2;
            if (!Less{}(items_[i], items_[parent])) return;
            std::swap(items_[i], items_[parent]);
            i = parent;
        }
    }

    void sift_down(std::size_t i) {
        for (;;) {
            std::size_t child = 2 * i + 1;
            if (child >= items_.size()) return;
            if (child + 1 < items_.size() && Less{}(items_[child + 1], items_[child])) ++child;
            if (!Less{}(items_[child], items_[i])) return;
            std::swap(items_[i], items_[child]);
            i = child;
        }
    }

    std::vector<T> items_;
};
