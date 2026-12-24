#pragma once
#include <cstddef>
#include <new>
#include <sys/mman.h>
#include <unistd.h>

class PrefaultedBuffer {
public:
    explicit PrefaultedBuffer(std::size_t bytes) : size_(bytes) {
        // TODO
    }
    ~PrefaultedBuffer() {
        // TODO
    }
    PrefaultedBuffer(const PrefaultedBuffer&) = delete;
    PrefaultedBuffer& operator=(const PrefaultedBuffer&) = delete;

    std::byte* data() { return data_; }
    std::size_t size() const { return size_; }

private:
    std::byte* data_ = nullptr;
    std::size_t size_;
};
