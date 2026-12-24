#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>

struct Usage {
    std::size_t live_bytes = 0;    // allocated and not yet freed
    std::size_t peak_bytes = 0;    // the highest live_bytes has been
    std::size_t allocations = 0;   // calls to allocate
};

template <class T>
class TrackingAllocator {
public:
    using value_type = T;

    explicit TrackingAllocator(Usage& usage) noexcept : usage_(&usage) {}

    template <class U>
    TrackingAllocator(const TrackingAllocator<U>& other) noexcept : usage_(other.usage()) {}

    T* allocate(std::size_t n) {
        return std::allocator<T>{}.allocate(n);  // TODO: keep count
    }

    void deallocate(T* p, std::size_t n) noexcept {
        std::allocator<T>{}.deallocate(p, n);  // TODO: keep count
    }

    Usage* usage() const noexcept { return usage_; }

    template <class U>
    friend bool operator==(const TrackingAllocator&, const TrackingAllocator<U>&) noexcept {
        return true;  // TODO: is it?
    }

private:
    Usage* usage_;
};
