#pragma once
#include <cstddef>

class Memory {
public:
    void* allocate(std::size_t size) {
        if (size > capacity - used_) return nullptr;  // also keeps the sum below from wrapping round
        // used_ and capacity are multiples of 16, so the rounded size fits whenever the size does.
        void* p = buffer_ + used_;
        used_ += (size + 15) / 16 * 16;
        return p;
    }

private:
    static constexpr std::size_t capacity = 4096;

    alignas(16) unsigned char buffer_[capacity];
    std::size_t used_ = 0;
};
