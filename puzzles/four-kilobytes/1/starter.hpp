#pragma once
#include <cstddef>

class Memory {
public:
    // Returns the address of `size` bytes that nobody else has.
    void* allocate(std::size_t size) {
        (void)size;
        return nullptr;  // TODO
    }

private:
    unsigned char buffer_[4096];
};
