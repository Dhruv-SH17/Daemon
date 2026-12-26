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
        const Place p = last_;
        if (p.offset == 0) blocks_.push_back(std::allocator<T>{}.allocate(p.block + 1));
        std::construct_at(blocks_[p.block] + p.offset, std::move(value));
        ++size_;
        last_ = p.offset == p.block ? Place{p.block + 1, 0} : Place{p.block, p.offset + 1};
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
        std::size_t k = 0;  // looks at one block after another
        while (before(k + 1) <= i) ++k;
        return {k, i - before(k)};
    }

    Place last_{0, 0};  // where the next element goes
    std::vector<T*> blocks_;
    std::size_t size_ = 0;
};
