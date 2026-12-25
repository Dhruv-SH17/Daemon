#pragma once
#include <exception>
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

    // TODO: store one or the other
    Expected(const T&) {}
    Expected(T&&) {}
    Expected(Unexpected<E>) {}

    bool has_value() const noexcept { return false; }
    explicit operator bool() const noexcept { return has_value(); }

    T& operator*() & { std::terminate(); }
    const T& operator*() const& { std::terminate(); }
    T&& operator*() && { std::terminate(); }
    T* operator->() { return nullptr; }
    const T* operator->() const { return nullptr; }

    T& value() & { std::terminate(); }
    const T& value() const& { std::terminate(); }
    T&& value() && { std::terminate(); }

    E& error() & { std::terminate(); }
    const E& error() const& { std::terminate(); }
    E&& error() && { std::terminate(); }

    template <class U>
    T value_or(U&& other) const& { return static_cast<T>(std::forward<U>(other)); }
    template <class U>
    T value_or(U&& other) && { return static_cast<T>(std::forward<U>(other)); }

    template <class F>
    auto and_then(F&&) const& { return std::invoke_result_t<F, const T&>(Unexpected<E>{error()}); }
    template <class F>
    auto and_then(F&&) && { return std::invoke_result_t<F, T>(Unexpected<E>{std::move(error_())}); }

    template <class F>
    auto transform(F&&) const& { return Expected<std::remove_cvref_t<std::invoke_result_t<F, const T&>>, E>(Unexpected<E>{error()}); }
    template <class F>
    auto transform(F&&) && { return Expected<std::remove_cvref_t<std::invoke_result_t<F, T>>, E>(Unexpected<E>{std::move(error_())}); }

private:
    E& error_() { std::terminate(); }
};
