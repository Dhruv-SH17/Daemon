#pragma once
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <utility>

template <class T>
class Vector {
public:
    Vector() noexcept = default;

    Vector(const Vector& other) {
        // TODO
        (void)other;
    }

    Vector(Vector&& other) noexcept {
        // TODO
        (void)other;
    }

    Vector& operator=(const Vector& other) {
        // TODO
        (void)other;
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    ~Vector() {
        // TODO
    }

    void push_back(const T& value) {
        // TODO
        (void)value;
    }

    void push_back(T&& value) {
        // TODO
        (void)value;
    }

    // Constructs a new last element in place, and returns it.
    template <class... Args>
    T& emplace_back(Args&&... args) {
        // TODO
        ((void)args, ...);
        std::abort();
    }

    // Precondition: not empty.
    void pop_back() noexcept {
        // TODO
    }

    void reserve(std::size_t n) {
        // TODO
        (void)n;
    }

    void clear() noexcept {
        // TODO
    }

    std::size_t size() const noexcept { return 0; }      // TODO
    std::size_t capacity() const noexcept { return 0; }  // TODO
    T* data() noexcept { return nullptr; }               // TODO
    const T* data() const noexcept { return nullptr; }   // TODO

    bool empty() const noexcept { return size() == 0; }
    T& operator[](std::size_t i) { return data()[i]; }
    const T& operator[](std::size_t i) const { return data()[i]; }
    T* begin() noexcept { return data(); }
    T* end() noexcept { return data() + size(); }
    const T* begin() const noexcept { return data(); }
    const T* end() const noexcept { return data() + size(); }

private:
    // TODO: storage
};
