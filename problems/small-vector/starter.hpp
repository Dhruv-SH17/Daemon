#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <new>
#include <utility>

template <class T, std::size_t N>
class SmallVector {
    static_assert(N >= 1);

public:
    SmallVector() noexcept {
        // TODO
    }
    SmallVector(const SmallVector& other) {
        (void)other;  // TODO
    }
    SmallVector(SmallVector&& other) noexcept {
        (void)other;  // TODO
    }
    SmallVector& operator=(const SmallVector& other) {
        (void)other;  // TODO
        return *this;
    }
    SmallVector& operator=(SmallVector&& other) noexcept {
        (void)other;  // TODO
        return *this;
    }
    ~SmallVector() {
        // TODO
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        ((void)args, ...);  // TODO
        std::abort();
    }

    void pop_back() noexcept {
        // TODO
    }
    void clear() noexcept {
        // TODO
    }
    void reserve(std::size_t n) {
        (void)n;  // TODO
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }
    bool is_inline() const noexcept {
        return true;  // TODO
    }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }
    T& operator[](std::size_t i) noexcept { return data_[i]; }
    const T& operator[](std::size_t i) const noexcept { return data_[i]; }
    T* begin() noexcept { return data_; }
    T* end() noexcept { return data_ + size_; }
    const T* begin() const noexcept { return data_; }
    const T* end() const noexcept { return data_ + size_; }

private:
    T* data_ = nullptr;  // TODO: points to the inline storage or to the heap
    std::size_t size_ = 0;
    std::size_t capacity_ = N;
    // TODO: inline storage
};
