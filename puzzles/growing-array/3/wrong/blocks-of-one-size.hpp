#pragma once
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

// Little empty room, but the list of blocks grows as fast as the array does.
template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() {
        for (std::size_t i = 0; i < size_; ++i) std::destroy_at(&(*this)[i]);
        for (T* b : blocks_) std::allocator<T>{}.deallocate(b, block_size);
    }

    void push_back(T value) {
        if (size_ % block_size == 0) blocks_.push_back(std::allocator<T>{}.allocate(block_size));
        std::construct_at(blocks_.back() + size_ % block_size, std::move(value));
        ++size_;
    }

    T& operator[](std::size_t i) { return blocks_[i / block_size][i % block_size]; }

    std::size_t size() const { return size_; }

private:
    static constexpr std::size_t block_size = 32;
    std::vector<T*> blocks_;
    std::size_t size_ = 0;
};
