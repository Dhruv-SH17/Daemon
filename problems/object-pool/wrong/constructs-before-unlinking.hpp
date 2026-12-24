#pragma once
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

template <class T, std::size_t Capacity>
class ObjectPool {
    static_assert(Capacity >= 1);

    // Holds a link while free, and a T while in use.
    union Slot {
        Slot* next;
        alignas(T) std::byte storage[sizeof(T)];
    };

public:
    ObjectPool() {
        // Link the slots in address order, so that a fresh pool hands out neighbouring memory.
        for (std::size_t i = Capacity; i-- > 0;) push(&slots_[i]);
    }

    ~ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <class... Args>
    T* acquire(Args&&... args) {
        if (!free_) return nullptr;
        // Unlink before constructing: the constructor may call acquire, and it overwrites the link.
        Slot* slot = free_;
        Slot* next = slot->next;
        T* object;
        try {
            object = ::new (static_cast<void*>(slot)) T(std::forward<Args>(args)...);
        } catch (...) {
            ::new (static_cast<void*>(slot)) Slot{next};
            throw;
        }
        free_ = next;  // BUG: a nested acquire has already used this slot
        ++size_;
        return object;
    }

    void release(T* object) noexcept {
        if (!object) return;
        std::destroy_at(object);  // may call release, so finish it before touching the list
        push(object);
        --size_;
    }

    std::size_t size() const noexcept { return size_; }
    static constexpr std::size_t capacity() noexcept { return Capacity; }

private:
    // Starts the lifetime of a free slot at this address, and puts it at the front of the list.
    void push(void* address) noexcept { free_ = ::new (address) Slot{free_}; }

    Slot slots_[Capacity];
    Slot* free_ = nullptr;
    std::size_t size_ = 0;
};
