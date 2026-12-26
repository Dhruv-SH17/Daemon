#pragma once
#include <cmath>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

// Block k has room for k + 1 elements. With n elements, the last block and the list of blocks are both about sqrt(2n) long.
template <class T>
class Array {
public:
    Array() = default;
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    ~Array() {
        std::size_t left = size_;
        for (std::size_t k = 0; k < blocks_.size(); ++k) {
            const std::size_t n = left < k + 1 ? left : k + 1;
            std::destroy_n(blocks_[k], n);
            std::allocator<T>{}.deallocate(blocks_[k], k + 1);
            left -= n;
        }
    }

    void push_back(T value) {
        const Place p = place(size_);
        if (p.offset == 0) blocks_.push_back(std::allocator<T>{}.allocate(p.block + 1));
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

    // How many elements are in the blocks before block k: 1 + 2 + ... + k.
    static std::size_t before(std::size_t k) { return k * (k + 1) / 2; }

    static Place place(std::size_t i) {
        auto k = static_cast<std::size_t>((std::sqrt(8.0 * static_cast<double>(i) + 1.0) - 1.0) / 2.0);
        // The square root is rounded, so it can be one out at the edge of a block.
        if (before(k) > i) --k;
        else if (before(k + 1) <= i) ++k;
        return {k, i - before(k)};
    }

    std::vector<T*> blocks_;
    std::size_t size_ = 0;
};
