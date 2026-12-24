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

    // Containers use this to turn the allocator you gave them into one for their nodes.
    template <class U>
    TrackingAllocator(const TrackingAllocator<U>& other) noexcept : usage_(other.usage()) {}

    T* allocate(std::size_t n) {
        T* p = std::allocator<T>{}.allocate(n);  // may throw, so count afterwards
        usage_->live_bytes += n * sizeof(T);
        usage_->peak_bytes = std::max(usage_->peak_bytes, usage_->live_bytes);
        ++usage_->allocations;
        return p;
    }

    void deallocate(T* p, std::size_t n) noexcept {
        usage_->live_bytes -= n * sizeof(T);
        std::allocator<T>{}.deallocate(p, n);
    }

    Usage* usage() const noexcept { return usage_; }

    template <class U>
    friend bool operator==(const TrackingAllocator& a, const TrackingAllocator<U>& b) noexcept {
        return a.usage() == b.usage();
    }

private:
    Usage* usage_;
};
