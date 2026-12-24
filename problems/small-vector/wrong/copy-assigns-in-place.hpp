#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <new>
#include <utility>

template <class T, std::size_t N>
class SmallVector {
    static_assert(N >= 1);

public:
    SmallVector() noexcept : data_(inline_data()) {}

    // Delegating means the object already exists, so the destructor cleans up if a copy throws.
    SmallVector(const SmallVector& other) : SmallVector() {
        reserve(other.size_);
        for (const T& x : other) emplace_back(x);
    }

    SmallVector(SmallVector&& other) noexcept : SmallVector() { take(other); }

    SmallVector& operator=(const SmallVector& other) {
        if (this != &other) {
            clear();
            reserve(other.size_);
            for (const T& x : other) emplace_back(x);
        }
        return *this;
    }

    SmallVector& operator=(SmallVector&& other) noexcept {
        if (this != &other) {
            release();
            take(other);
        }
        return *this;
    }

    ~SmallVector() { release(); }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ < capacity_) {
            ::new (static_cast<void*>(data_ + size_)) T(std::forward<Args>(args)...);
        } else {
            const std::size_t bigger = capacity_ * 2;
            T* fresh = std::allocator<T>{}.allocate(bigger);
            try {
                // The new element first: args may refer to an old one, and this may throw.
                ::new (static_cast<void*>(fresh + size_)) T(std::forward<Args>(args)...);
            } catch (...) {
                std::allocator<T>{}.deallocate(fresh, bigger);
                throw;
            }
            move_to(fresh, bigger);
        }
        return data_[size_++];
    }

    void pop_back() noexcept { std::destroy_at(data_ + --size_); }

    void clear() noexcept {
        std::destroy_n(data_, size_);
        size_ = 0;
    }

    void reserve(std::size_t n) {
        if (n > capacity_) move_to(std::allocator<T>{}.allocate(n), n);
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }
    bool is_inline() const noexcept { return data_ == inline_data(); }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }
    T& operator[](std::size_t i) noexcept { return data_[i]; }
    const T& operator[](std::size_t i) const noexcept { return data_[i]; }
    T* begin() noexcept { return data_; }
    T* end() noexcept { return data_ + size_; }
    const T* begin() const noexcept { return data_; }
    const T* end() const noexcept { return data_ + size_; }

private:
    T* inline_data() noexcept { return reinterpret_cast<T*>(buffer_); }
    const T* inline_data() const noexcept { return reinterpret_cast<const T*>(buffer_); }

    // Moves the elements into raw memory at `to`, and makes that the storage.
    void move_to(T* to, std::size_t capacity) noexcept {
        std::uninitialized_move_n(data_, size_, to);
        std::destroy_n(data_, size_);
        free_heap();
        data_ = to;
        capacity_ = capacity;
    }

    void free_heap() noexcept {
        if (!is_inline()) std::allocator<T>{}.deallocate(data_, capacity_);
    }

    // Destroys everything, and goes back to empty and inline.
    void release() noexcept {
        clear();
        free_heap();
        data_ = inline_data();
        capacity_ = N;
    }

    // Precondition: this is empty and inline. Leaves `other` the same way.
    void take(SmallVector& other) noexcept {
        if (other.is_inline()) {
            std::uninitialized_move_n(other.data_, other.size_, data_);
            size_ = other.size_;
            other.clear();
        } else {
            data_ = std::exchange(other.data_, other.inline_data());
            size_ = std::exchange(other.size_, 0);
            capacity_ = std::exchange(other.capacity_, N);
        }
    }

    T* data_;  // points to buffer_ or to the heap
    std::size_t size_ = 0;
    std::size_t capacity_ = N;
    alignas(T) std::byte buffer_[N * sizeof(T)];
};
