#pragma once
#include <cstddef>

class Memory {
public:
    void* allocate(std::size_t size) {
        if (size > 4096 - used_) return nullptr;
        void* p = buffer_ + used_;
        used_ += size;
        return p;
    }

private:
    alignas(16) unsigned char buffer_[4096];
    std::size_t used_ = 0;
};
