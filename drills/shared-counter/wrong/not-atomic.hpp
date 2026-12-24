#pragma once
#include <atomic>
#include <cstdint>
#include <new>
#include <sys/mman.h>

class SharedCounter {
public:
    SharedCounter() {
        void* p = ::mmap(nullptr, sizeof(Counter), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) throw std::bad_alloc{};
        counter_ = ::new (p) Counter{0};
    }
    ~SharedCounter() { ::munmap(counter_, sizeof(Counter)); }

    SharedCounter(const SharedCounter&) = delete;
    SharedCounter& operator=(const SharedCounter&) = delete;

    void add(std::uint64_t n) { counter_->store(counter_->load(std::memory_order_relaxed) + n, std::memory_order_relaxed); }
    std::uint64_t value() const { return counter_->load(std::memory_order_relaxed); }

private:
    using Counter = std::atomic<std::uint64_t>;
    static_assert(Counter::is_always_lock_free, "a lock inside the library would not be shared between processes");
    Counter* counter_;
};
