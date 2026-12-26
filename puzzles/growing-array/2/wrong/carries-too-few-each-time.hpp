#pragma once
#include <cstddef>
#include <memory>
#include <utility>

// Keeps the old block for a while, and carries one element over on each push. But the new block is only half as big again,
// so it fills up before the old one is empty, and the rest have to go all at once.
template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() {
        for (std::size_t i = 0; i < size_; ++i) std::destroy_at(&(*this)[i]);
        free_block(old_, old_capacity_);
        free_block(data_, capacity_);
    }

    void push_back(T value) {
        if (size_ == capacity_) {
            while (old_) carry_one();
            old_ = data_;
            old_capacity_ = capacity_;
            old_size_ = size_;
            carried_ = 0;
            capacity_ = capacity_ + capacity_ / 2 + 1;
            data_ = std::allocator<T>{}.allocate(capacity_);
        }
        std::construct_at(data_ + size_, std::move(value));
        ++size_;
        if (old_) carry_one();
    }

    T& operator[](std::size_t i) { return old_ && i >= carried_ && i < old_size_ ? old_[i] : data_[i]; }

    std::size_t size() const { return size_; }

private:
    static void free_block(T* p, std::size_t n) {
        if (p) std::allocator<T>{}.deallocate(p, n);
    }

    void carry_one() {
        std::construct_at(data_ + carried_, std::move(old_[carried_]));
        std::destroy_at(old_ + carried_);
        if (++carried_ == old_size_) {
            free_block(old_, old_capacity_);
            old_ = nullptr;
        }
    }

    T* data_ = nullptr;
    T* old_ = nullptr;
    std::size_t size_ = 0, capacity_ = 0, old_size_ = 0, old_capacity_ = 0, carried_ = 0;
};
