#pragma once
#include <cstddef>

class Memory {
public:
    void* allocate(std::size_t size) {
        const std::size_t rounded = (size + 15) / 16 * 16;  // an enormous size becomes 0
        if (used_ + rounded > 4096) return nullptr;
        void* p = buffer_ + used_;
        used_ += rounded;
        return p;
    }

private:
    alignas(16) unsigned char buffer_[4096];
    std::size_t used_ = 0;
};
