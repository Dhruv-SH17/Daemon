#pragma once
#include <exception>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template <class E>
struct Unexpected {
    E error;
};
template <class E>
Unexpected(E) -> Unexpected<E>;

template <class E>
class BadExpectedAccess : public std::exception {
public:
    explicit BadExpectedAccess(E e) : error_(std::move(e)) {}
    const char* what() const noexcept override { return "Expected holds an error"; }
    const E& error() const noexcept { return error_; }

private:
    E error_;
};

template <class T, class E>
class Expected {
public:
    using value_type = T;
    using error_type = E;

    Expected(const T& value) : ok_(true) { std::construct_at(&value_, value); }
    Expected(T&& value) : ok_(true) { std::construct_at(&value_, std::move(value)); }
    Expected(Unexpected<E> e) : ok_(false) { std::construct_at(&error_, std::move(e.error)); }

    Expected(const Expected& other) : ok_(other.ok_) {
        if (ok_) std::construct_at(&value_, other.value_);
        else std::construct_at(&error_, other.error_);
    }
    Expected(Expected&& other) noexcept(std::is_nothrow_move_constructible_v<T>) : ok_(other.ok_) {
        if (ok_) std::construct_at(&value_, std::move(other.value_));
        else std::construct_at(&error_, std::move(other.error_));
    }
    ~Expected() {
        if (ok_) std::destroy_at(&value_);
        else std::destroy_at(&error_);
    }

    Expected& operator=(const Expected& other) {
        if (ok_ && other.ok_) value_ = other.value_;
        else if (!ok_ && !other.ok_) error_ = other.error_;
        else *this = Expected(other);  // the copy is the only step that can fail before the move below
        return *this;
    }
    Expected& operator=(Expected&& other) {
        if (ok_ && other.ok_) {
            value_ = std::move(other.value_);
        } else if (!ok_ && !other.ok_) {
            error_ = std::move(other.error_);
        } else if (ok_) {
            std::destroy_at(&value_);
            std::construct_at(&error_, std::move(other.error_));  // never throws
            ok_ = false;
        } else {
            E kept = std::move(error_);
            std::destroy_at(&error_);
            try {
                std::construct_at(&value_, std::move(other.value_));
            } catch (...) {
                std::construct_at(&error_, std::move(kept));
                throw;
            }
            ok_ = true;
        }
        return *this;
    }

    bool has_value() const noexcept { return ok_; }
    explicit operator bool() const noexcept { return ok_; }

    T& operator*() & { return value_; }
    const T& operator*() const& { return value_; }
    T&& operator*() && { return std::move(value_); }
    T* operator->() { return std::addressof(value_); }
    const T* operator->() const { return std::addressof(value_); }

    T& value() & { return check(), value_; }
    const T& value() const& { return check(), value_; }
    T&& value() && {
        if (!ok_) throw BadExpectedAccess<E>(std::move(error_));
        return std::move(value_);
    }

    E& error() & { return error_; }
    const E& error() const& { return error_; }
    E&& error() && { return std::move(error_); }

    template <class U>
    T value_or(U&& other) const& {
        return ok_ ? value_ : static_cast<T>(std::forward<U>(other));
    }
    template <class U>
    T value_or(U&& other) && {
        return ok_ ? std::move(value_) : static_cast<T>(std::forward<U>(other));
    }

    template <class F>
    auto and_then(F&& f) const& {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const T&>>;
        return ok_ ? R(std::invoke(std::forward<F>(f), value_)) : R(Unexpected<E>{error_});
    }
    template <class F>
    auto and_then(F&& f) && {
        using R = std::remove_cvref_t<std::invoke_result_t<F, T>>;
        return ok_ ? R(std::invoke(std::forward<F>(f), std::move(value_))) : R(Unexpected<E>{std::move(error_)});
    }

    template <class F>
    auto transform(F&& f) const& {
        using R = Expected<std::remove_cvref_t<std::invoke_result_t<F, const T&>>, E>;
        return ok_ ? R(std::invoke(std::forward<F>(f), value_)) : R(Unexpected<E>{error_});
    }
    template <class F>
    auto transform(F&& f) && {
        using R = Expected<std::remove_cvref_t<std::invoke_result_t<F, T>>, E>;
        return ok_ ? R(std::invoke(std::forward<F>(f), std::move(value_))) : R(Unexpected<E>{std::move(error_)});
    }

private:
    void check() const {
        if (!ok_) throw BadExpectedAccess<E>(error_);
    }

    union {
        T value_;
        E error_;
    };
    bool ok_;
};
