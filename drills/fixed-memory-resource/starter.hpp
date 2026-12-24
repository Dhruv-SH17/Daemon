#pragma once
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <new>
#include <span>

class BufferResource : public std::pmr::memory_resource {
public:
    explicit BufferResource(std::span<std::byte> buffer) noexcept : buffer_(buffer) {}

    std::size_t used() const noexcept {
        return 0;  // TODO
    }

private:
    void* do_allocate(std::size_t bytes, std::size_t align) override {
        (void)bytes, (void)align;  // TODO
        throw std::bad_alloc();
    }

    void do_deallocate(void* p, std::size_t bytes, std::size_t align) override {
        (void)p, (void)bytes, (void)align;  // TODO
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        (void)other;  // TODO
        return false;
    }

    std::span<std::byte> buffer_;
};
