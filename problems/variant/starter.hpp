#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>  // for std::bad_variant_access only

template <class... Ts>
class Variant {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    // Holds a value-initialised first type.
    Variant() {
        // TODO
    }

    template <class T>
        requires(std::is_same_v<std::remove_cvref_t<T>, Ts> || ...)
    Variant(T&& value) {
        (void)value;  // TODO
    }

    Variant(const Variant& other) {
        (void)other;  // TODO
    }
    Variant(Variant&& other) noexcept {
        (void)other;  // TODO
    }
    Variant& operator=(const Variant& other) {
        (void)other;  // TODO
        return *this;
    }
    Variant& operator=(Variant&& other) noexcept {
        (void)other;  // TODO
        return *this;
    }

    // TODO: must be trivial when all of Ts are trivially destructible
    ~Variant() {}

    template <class T, class... Args>
    T& emplace(Args&&... args) {
        ((void)args, ...);  // TODO
        std::abort();
    }

    std::size_t index() const noexcept {
        return npos;  // TODO
    }

    template <class T>
    bool holds() const noexcept {
        return false;  // TODO
    }

    template <class T>
    T* get_if() noexcept {
        return nullptr;  // TODO
    }
    template <class T>
    const T* get_if() const noexcept {
        return nullptr;  // TODO
    }

    template <class T>
    T& get() {
        throw std::bad_variant_access();  // TODO
    }
    template <class T>
    const T& get() const {
        throw std::bad_variant_access();  // TODO
    }

    template <class F>
    decltype(auto) visit(F&& f) {
        // TODO
        using First = std::tuple_element_t<0, std::tuple<Ts...>>;
        return std::invoke(f, get<First>());
    }
    template <class F>
    decltype(auto) visit(F&& f) const {
        // TODO
        using First = std::tuple_element_t<0, std::tuple<Ts...>>;
        return std::invoke(f, get<First>());
    }

private:
    // TODO: storage
};

template <class... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};
template <class... Fs>
Overloaded(Fs...) -> Overloaded<Fs...>;
