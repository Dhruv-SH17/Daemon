#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>
#include <variant>  // for std::bad_variant_access only

template <class... Ts>
class Variant {
    static_assert(sizeof...(Ts) >= 1 && sizeof...(Ts) <= 250);

    template <class T>
    static constexpr bool is_one = (std::is_same_v<T, Ts> || ...);

    template <class T>
    static constexpr std::size_t index_of = [] {
        std::size_t i = 0;
        (void)((std::is_same_v<T, Ts> || (++i, false)) || ...);  // stops at the match
        return i;
    }();

    template <std::size_t, class T, class...>
    struct FirstOf { using type = T; };
    using First = typename FirstOf<0, Ts...>::type;

public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Variant() { construct<First>(); }

    template <class T>
        requires is_one<std::remove_cvref_t<T>>
    Variant(T&& value) {
        construct<std::remove_cvref_t<T>>(std::forward<T>(value));
    }

    Variant(const Variant& other) {
        other.with_type([&]<class T>() { construct<T>(other.ref<T>()); });
    }

    Variant(Variant&& other) noexcept {
        other.with_type([&]<class T>() { construct<T>(std::move(other.ref<T>())); });
    }

    Variant& operator=(const Variant& other) {
        if (tag_ == other.tag_) {
            with_type([&]<class T>() { ref<T>() = other.ref<T>(); });
        } else {
            Variant copy(other);  // may throw, but nothing has changed yet
            *this = std::move(copy);
        }
        return *this;
    }

    Variant& operator=(Variant&& other) noexcept {
        if (tag_ == other.tag_) {
            with_type([&]<class T>() { ref<T>() = std::move(other.ref<T>()); });
        } else {
            tag_ = kNone;
            other.with_type([&]<class T>() { construct<T>(std::move(other.ref<T>())); });
        }
        return *this;
    }

    ~Variant() requires(std::is_trivially_destructible_v<Ts> && ...) = default;
    ~Variant() { destroy(); }

    template <class T, class... Args>
    T& emplace(Args&&... args) {
        destroy();
        construct<T>(std::forward<Args>(args)...);
        return ref<T>();
    }

    std::size_t index() const noexcept { return tag_ == kNone ? npos : tag_; }

    template <class T>
    bool holds() const noexcept {
        static_assert(is_one<T>);
        return tag_ == index_of<T>;
    }

    template <class T>
    T* get_if() noexcept { return holds<T>() ? &ref<T>() : nullptr; }
    template <class T>
    const T* get_if() const noexcept { return holds<T>() ? &ref<T>() : nullptr; }

    template <class T>
    T& get() {
        if (!holds<T>()) throw std::bad_variant_access();
        return ref<T>();
    }
    template <class T>
    const T& get() const {
        if (!holds<T>()) throw std::bad_variant_access();
        return ref<T>();
    }

    template <class F>
    decltype(auto) visit(F&& f) { return visit_on(*this, f); }
    template <class F>
    decltype(auto) visit(F&& f) const { return visit_on(*this, f); }

private:
    static constexpr unsigned char kNone = 255;

    template <class T>
    T& ref() noexcept { return *std::launder(reinterpret_cast<T*>(storage_)); }
    template <class T>
    const T& ref() const noexcept { return *std::launder(reinterpret_cast<const T*>(storage_)); }

    // Precondition: there is no value.
    template <class T, class... Args>
    void construct(Args&&... args) {
        ::new (static_cast<void*>(storage_)) T(std::forward<Args>(args)...);
        tag_ = static_cast<unsigned char>(index_of<T>);  // only once the constructor has succeeded
    }

    void destroy() noexcept {
        with_type([&]<class T>() { ref<T>().~T(); });
        tag_ = kNone;
    }

    // Calls f<T>() for the type held now, or does nothing if there's no value.
    template <class F>
    void with_type(F&& f) const {
        std::size_t i = 0;
        (void)((i++ == tag_ && (f.template operator()<Ts>(), true)) || ...);
    }

    template <class T, class R, class Self, class F>
    static R call(Self& self, F& f) { return std::invoke(f, self.template ref<T>()); }

    template <class Self, class F>
    static decltype(auto) visit_on(Self& self, F& f) {
        using R = decltype(std::invoke(f, self.template ref<First>()));
        static constexpr R (*table[])(Self&, F&) = {&Variant::call<Ts, R, Self, F>...};
        if (self.tag_ == kNone) throw std::bad_variant_access();
        return table[self.tag_](self, f);
    }

    alignas(Ts...) std::byte storage_[std::max({sizeof(Ts)...})];
    unsigned char tag_ = kNone;
};

template <class... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;  // without this, the calls would be ambiguous
};
template <class... Fs>
Overloaded(Fs...) -> Overloaded<Fs...>;
