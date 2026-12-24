#pragma once
#include <memory>
#include <new>

template <class T>
void end_lifetimes(T* first, T* last) noexcept {
    (void)first, (void)last;  // TODO
}

template <class T>
T* copy_to_raw(const T* first, const T* last, T* out) {
    (void)first, (void)last;  // TODO
    return out;
}
