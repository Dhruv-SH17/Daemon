#pragma once
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

// BUG: searches for a free slot, so acquire is O(n), and it doesn't reuse the latest slot first.
template <class T, std::size_t Capacity>
class ObjectPool {
public:
    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <class... Args>
    T* acquire(Args&&... args) {
        for (Slot& s : slots_) {
            if (s.used) continue;
            s.used = true;
            ++size_;
            try {
                return ::new (static_cast<void*>(s.storage)) T(std::forward<Args>(args)...);
            } catch (...) {
                s.used = false;
                --size_;
                throw;
            }
        }
        return nullptr;
    }

    void release(T* object) noexcept {
        if (!object) return;
        std::destroy_at(object);
        reinterpret_cast<Slot*>(object)->used = false;
        --size_;
    }

    std::size_t size() const noexcept { return size_; }
    static constexpr std::size_t capacity() noexcept { return Capacity; }

private:
    struct Slot {
        alignas(T) std::byte storage[sizeof(T)];
        bool used = false;
    };
    Slot slots_[Capacity];
    std::size_t size_ = 0;
};
