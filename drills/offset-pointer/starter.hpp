#pragma once
#include <cstdint>

template <class T>
class OffsetPtr {
public:
    // TODO: this stores an address, which means nothing in another process
    OffsetPtr() = default;
    OffsetPtr(T* p) : p_(p) {}

    T* get() const { return p_; }
    T& operator*() const { return *get(); }
    T* operator->() const { return get(); }
    explicit operator bool() const { return get() != nullptr; }

private:
    T* p_ = nullptr;
};
