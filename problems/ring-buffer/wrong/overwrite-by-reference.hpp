#pragma once
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>

template <class T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity >= 1);

public:
    RingBuffer() noexcept = default;
    ~RingBuffer() { clear(); }

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    template <class... Args>
    bool try_emplace(Args&&... args) {
        if (full()) return false;
        std::construct_at(slot(size_), std::forward<Args>(args)...);
        ++size_;  // only once construction has succeeded
        return true;
    }

    // Taking the argument by value makes push_overwrite(buffer[0]) safe.
    bool push_overwrite(const T& value) requires std::is_copy_constructible_v<T> {
        const bool dropped = full();
        if (dropped) drop_oldest();
        std::construct_at(slot(size_), value);
        ++size_;
        return dropped;
    }
    bool push_overwrite(T&& value) {
        const bool dropped = full();
        if (dropped) drop_oldest();
        std::construct_at(slot(size_), std::move(value));
        ++size_;
        return dropped;
    }

    std::optional<T> try_pop() {
        if (empty()) return std::nullopt;
        std::optional<T> out(std::move((*this)[0]));
        drop_oldest();
        return out;
    }

    void clear() noexcept {
        while (!empty()) drop_oldest();
    }

    T& operator[](std::size_t i) noexcept { return *std::launder(slot(i)); }
    const T& operator[](std::size_t i) const noexcept {
        return *std::launder(reinterpret_cast<const T*>(storage_ + offset(i)));
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    bool full() const noexcept { return size_ == Capacity; }

private:
    // The byte offset of the slot that is i places after the oldest item.
    std::size_t offset(std::size_t i) const noexcept {
        std::size_t index = head_ + i;
        if (index >= Capacity) index -= Capacity;  // head_ and i are below Capacity, so once is enough
        return index * sizeof(T);
    }

    T* slot(std::size_t i) noexcept { return reinterpret_cast<T*>(storage_ + offset(i)); }

    void drop_oldest() noexcept {
        std::destroy_at(std::launder(slot(0)));
        head_ = head_ + 1 == Capacity ? 0 : head_ + 1;
        --size_;
    }

    alignas(T) std::byte storage_[Capacity * sizeof(T)];  // only bytes: no T exists until construct_at
    std::size_t head_ = 0;                                // slot of the oldest item
    std::size_t size_ = 0;
};
