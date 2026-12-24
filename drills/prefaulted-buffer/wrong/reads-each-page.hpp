#pragma once
#include <cstddef>
#include <new>
#include <sys/mman.h>
#include <unistd.h>

class PrefaultedBuffer {
public:
    explicit PrefaultedBuffer(std::size_t bytes) : size_(bytes) {
        void* p = ::mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) throw std::bad_alloc{};
        data_ = static_cast<std::byte*>(p);

        // One write per page. It must be a write: a read would only map the shared zero page.
        const auto page = static_cast<std::size_t>(::sysconf(_SC_PAGESIZE));
        for (std::size_t i = 0; i < bytes; i += page) (void)static_cast<volatile unsigned char*>(static_cast<void*>(data_))[i];
    }
    ~PrefaultedBuffer() { ::munmap(data_, size_); }

    PrefaultedBuffer(const PrefaultedBuffer&) = delete;
    PrefaultedBuffer& operator=(const PrefaultedBuffer&) = delete;

    std::byte* data() { return data_; }
    std::size_t size() const { return size_; }

private:
    std::byte* data_ = nullptr;
    std::size_t size_;
};
