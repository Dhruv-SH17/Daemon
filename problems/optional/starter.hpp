#pragma once
#include <cstdlib>
#include <memory>
#include <optional>  // for std::bad_optional_access only
#include <type_traits>
#include <utility>

template <class T>
class Optional {
public:
    Optional() noexcept {
        // TODO
    }

    Optional(const T& value) {
        // TODO
        (void)value;
    }

    Optional(T&& value) {
        // TODO
        (void)value;
    }

    Optional(const Optional& other) {
        // TODO
        (void)other;
    }

    Optional(Optional&& other) {  // TODO: noexcept(...)
        // TODO
        (void)other;
    }

    Optional& operator=(const Optional& other) {
        // TODO
        (void)other;
        return *this;
    }

    Optional& operator=(Optional&& other) {  // TODO: noexcept(...)
        // TODO
        (void)other;
        return *this;
    }

    // TODO: must be trivial when T's destructor is
    ~Optional() {}

    template <class... Args>
    T& emplace(Args&&... args) {
        // TODO
        ((void)args, ...);
        std::abort();
    }

    void reset() noexcept {
        // TODO
    }

    bool has_value() const noexcept {
        // TODO
        return false;
    }

    explicit operator bool() const noexcept { return has_value(); }

    // Precondition for these: not empty.
    T& operator*() & { std::abort(); }                     // TODO
    const T& operator*() const& { std::abort(); }          // TODO
    T&& operator*() && { std::abort(); }                   // TODO
    T* operator->() { return std::addressof(**this); }
    const T* operator->() const { return std::addressof(**this); }

    // Throw std::bad_optional_access if empty.
    T& value() & { std::abort(); }                         // TODO
    const T& value() const& { std::abort(); }              // TODO

    template <class U>
    T value_or(U&& fallback) const& {
        // TODO
        return static_cast<T>(std::forward<U>(fallback));
    }

    template <class U>
    T value_or(U&& fallback) && {
        // TODO
        return static_cast<T>(std::forward<U>(fallback));
    }

private:
    // TODO: storage
};
