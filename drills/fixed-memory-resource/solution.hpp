#pragma once
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <new>
#include <span>

class BufferResource : public std::pmr::memory_resource {
public:
    explicit BufferResource(std::span<std::byte> buffer) noexcept : buffer_(buffer) {}

    std::size_t used() const noexcept { return used_; }

private:
    void* do_allocate(std::size_t bytes, std::size_t align) override {
        const auto address = reinterpret_cast<std::uintptr_t>(buffer_.data()) + used_;
        const std::size_t padding = (0 - address) & (align - 1);
        const std::size_t room = buffer_.size() - used_;
        if (padding > room || bytes > room - padding) throw std::bad_alloc();
        std::byte* p = buffer_.data() + used_ + padding;
        used_ += padding + bytes;
        return p;
    }

    void do_deallocate(void* p, std::size_t bytes, std::size_t) override {
        const auto start = static_cast<std::size_t>(static_cast<std::byte*>(p) - buffer_.data());
        if (start + bytes == used_) used_ = start;
    }

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

    std::span<std::byte> buffer_;
    std::size_t used_ = 0;
};
