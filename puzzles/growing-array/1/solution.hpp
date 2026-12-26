#pragma once
#include <cstddef>
#include <memory>
#include <utility>

template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() { clear(); }

    void push_back(T value) {
        if (size_ == capacity_) grow();
        std::construct_at(data_ + size_, std::move(value));
        ++size_;
    }

    T& operator[](std::size_t i) { return data_[i]; }

    std::size_t size() const { return size_; }

private:
    void grow() {
        const std::size_t bigger = capacity_ ? 2 * capacity_ : 1;
        T* data = std::allocator<T>{}.allocate(bigger);
        for (std::size_t i = 0; i < size_; ++i) std::construct_at(data + i, std::move(data_[i]));
        clear();  // the old elements have been moved from, but they're still objects
        data_ = data;
        capacity_ = bigger;
    }

    void clear() {
        std::destroy_n(data_, size_);
        if (data_) std::allocator<T>{}.deallocate(data_, capacity_);
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
