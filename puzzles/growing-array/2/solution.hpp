#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <memory>
#include <utility>

// Block k has room for 2^k elements, and an element never leaves the place where it was put.
template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() {
        for (std::size_t i = 0; i < size_; ++i) std::destroy_at(&(*this)[i]);
        for (std::size_t k = 0; k < blocks_.size() && blocks_[k]; ++k) std::allocator<T>{}.deallocate(blocks_[k], std::size_t{1} << k);
    }

    void push_back(T value) {
        const Place p = place(size_);
        if (p.offset == 0) blocks_[p.block] = std::allocator<T>{}.allocate(std::size_t{1} << p.block);
        std::construct_at(blocks_[p.block] + p.offset, std::move(value));
        ++size_;
    }

    T& operator[](std::size_t i) {
        const Place p = place(i);
        return blocks_[p.block][p.offset];
    }

    std::size_t size() const { return size_; }

private:
    struct Place { std::size_t block, offset; };

    // The blocks before block k hold 1 + 2 + ... + 2^(k-1) = 2^k - 1 elements, so in i + 1 the top bit is the block
    // and the bits below it are the offset.
    static Place place(std::size_t i) {
        const auto k = static_cast<std::size_t>(std::bit_width(i + 1) - 1);
        return {k, i + 1 - (std::size_t{1} << k)};
    }

    std::array<T*, 64> blocks_{};
    std::size_t size_ = 0;
};
