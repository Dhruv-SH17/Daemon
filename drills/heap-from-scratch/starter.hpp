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
        // TODO
    }

    void push(T item) {
        items_.push_back(std::move(item));  // TODO
    }

    const T& top() const { return items_.front(); }

    T pop() {
        T out = std::move(items_.back());  // TODO
        items_.pop_back();
        return out;
    }

    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

private:
    std::vector<T> items_;
};
