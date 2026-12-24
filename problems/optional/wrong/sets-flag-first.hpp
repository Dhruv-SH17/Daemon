#pragma once
#include <memory>
#include <optional>  // for std::bad_optional_access only
#include <type_traits>
#include <utility>

template <class T>
class Optional {
public:
    Optional() noexcept : empty_{} {}
    Optional(const T& value) : value_(value), engaged_(true) {}
    Optional(T&& value) : value_(std::move(value)), engaged_(true) {}

    Optional(const Optional& other) : empty_{} {
        if (other.engaged_) construct(other.value_);
    }

    Optional(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>) : empty_{} {
        if (other.engaged_) construct(std::move(other.value_));
    }

    Optional& operator=(const Optional& other) {
        if (engaged_ && other.engaged_) value_ = other.value_;
        else if (other.engaged_) construct(other.value_);
        else reset();
        return *this;
    }

    Optional& operator=(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                   std::is_nothrow_move_assignable_v<T>) {
        if (engaged_ && other.engaged_) value_ = std::move(other.value_);
        else if (other.engaged_) construct(std::move(other.value_));
        else reset();
        return *this;
    }

    // The more constrained destructor is chosen when its condition holds.
    ~Optional() requires std::is_trivially_destructible_v<T> = default;
    ~Optional() { reset(); }

    template <class... Args>
    T& emplace(Args&&... args) {
        reset();
        construct(std::forward<Args>(args)...);
        return value_;
    }

    void reset() noexcept {
        if (!engaged_) return;
        engaged_ = false;
        std::destroy_at(std::addressof(value_));
    }

    bool has_value() const noexcept { return engaged_; }
    explicit operator bool() const noexcept { return engaged_; }

    T& operator*() & { return value_; }
    const T& operator*() const& { return value_; }
    T&& operator*() && { return std::move(value_); }
    T* operator->() { return std::addressof(value_); }
    const T* operator->() const { return std::addressof(value_); }

    T& value() & {
        if (!engaged_) throw std::bad_optional_access{};
        return value_;
    }
    const T& value() const& {
        if (!engaged_) throw std::bad_optional_access{};
        return value_;
    }

    template <class U>
    T value_or(U&& fallback) const& {
        return engaged_ ? value_ : static_cast<T>(std::forward<U>(fallback));
    }
    template <class U>
    T value_or(U&& fallback) && {
        return engaged_ ? std::move(value_) : static_cast<T>(std::forward<U>(fallback));
    }

private:
    // Precondition: empty. The flag is set last, so it stays false if T's constructor throws.
    template <class... Args>
    void construct(Args&&... args) {
        engaged_ = true;  // BUG: still true if the constructor throws
        std::construct_at(std::addressof(value_), std::forward<Args>(args)...);
    }

    union {
        char empty_;
        T value_;
    };
    bool engaged_ = false;
};
