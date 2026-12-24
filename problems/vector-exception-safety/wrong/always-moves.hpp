#pragma once
#include <cstddef>
#include <memory>
#include <utility>

template <class T>
class Vector {
    // Owns raw memory only. It knows nothing about which slots hold live objects.
    struct Buffer {
        T* data = nullptr;
        std::size_t capacity = 0;

        Buffer() = default;
        explicit Buffer(std::size_t n) : data(n ? std::allocator<T>{}.allocate(n) : nullptr), capacity(n) {}
        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;
        ~Buffer() {
            if (data) std::allocator<T>{}.deallocate(data, capacity);
        }
        void swap(Buffer& other) noexcept {
            std::swap(data, other.data);
            std::swap(capacity, other.capacity);
        }
    };

public:
    Vector() noexcept = default;

    // If a copy throws, uninitialized_copy_n destroys the copies made so far and buf_ frees the memory.
    Vector(const Vector& other) : buf_(other.size_) {
        std::uninitialized_copy_n(other.buf_.data, other.size_, buf_.data);
        size_ = other.size_;
    }

    Vector(Vector&& other) noexcept { swap(other); }

    Vector& operator=(const Vector& other) {
        if (this != &other) Vector(other).swap(*this);
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        Vector(std::move(other)).swap(*this);
        return *this;
    }

    ~Vector() { std::destroy_n(buf_.data, size_); }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ < buf_.capacity) {
            T* slot = std::construct_at(buf_.data + size_, std::forward<Args>(args)...);
            ++size_;
            return *slot;
        }
        Buffer fresh(size_ ? size_ * 2 : 4);
        // Build the new element first: args may refer to an element of the old buffer.
        T* slot = std::construct_at(fresh.data + size_, std::forward<Args>(args)...);
        try {
            relocate_to(fresh);
        } catch (...) {
            std::destroy_at(slot);
            throw;
        }
        ++size_;
        return *slot;
    }

    void pop_back() noexcept { std::destroy_at(buf_.data + --size_); }

    void reserve(std::size_t n) {
        if (n <= buf_.capacity) return;
        Buffer fresh(n);
        relocate_to(fresh);
    }

    void clear() noexcept {
        std::destroy_n(buf_.data, size_);
        size_ = 0;
    }

    void swap(Vector& other) noexcept {
        buf_.swap(other.buf_);
        std::swap(size_, other.size_);
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return buf_.capacity; }
    bool empty() const noexcept { return size_ == 0; }
    T* data() noexcept { return buf_.data; }
    const T* data() const noexcept { return buf_.data; }
    T& operator[](std::size_t i) { return buf_.data[i]; }
    const T& operator[](std::size_t i) const { return buf_.data[i]; }
    T* begin() noexcept { return buf_.data; }
    T* end() noexcept { return buf_.data + size_; }
    const T* begin() const noexcept { return buf_.data; }
    const T* end() const noexcept { return buf_.data + size_; }

private:
    // Transfers the elements to `fresh`, then takes it over. If a copy throws, *this is unchanged.
    void relocate_to(Buffer& fresh) {
        std::size_t done = 0;
        try {
            for (; done < size_; ++done)
                std::construct_at(fresh.data + done, std::move(buf_.data[done]));  // BUG: can't roll back if this throws
        } catch (...) {
            std::destroy_n(fresh.data, done);
            throw;
        }
        // Nothing below can throw.
        std::destroy_n(buf_.data, size_);
        buf_.swap(fresh);
    }

    Buffer buf_;
    std::size_t size_ = 0;
};
