#pragma once
#include <memory>
#include <new>

template <class T>
void end_lifetimes(T* first, T* last) noexcept {
    for (; first != last; ++first) first->~T();
}

template <class T>
T* copy_to_raw(const T* first, const T* last, T* out) {
    if constexpr (requires { *out = *first; }) {
        while (first != last) *out++ = *first++;
        return out;
    }
    T* next = out;  // [out, next) holds finished copies
    try {
        for (; first != last; ++first, ++next) ::new (static_cast<void*>(next)) T(*first);
    } catch (...) {
        end_lifetimes(out, next);
        throw;
    }
    return next;
}
