#pragma once
#include <cstdint>

template <class T>
class OffsetPtr {
public:
    OffsetPtr() = default;
    OffsetPtr(T* p) { set(p); }
    OffsetPtr(const OffsetPtr& other) { set(other.get()); }  // the distance differs, so recompute it
    OffsetPtr& operator=(const OffsetPtr& other) {
        set(other.get());
        return *this;
    }

    T* get() const {
        if (offset_ == kNull) return nullptr;
        return reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(this) + offset_);
    }
    T& operator*() const { return *get(); }
    T* operator->() const { return get(); }
    explicit operator bool() const { return offset_ != kNull; }

private:
    // Both ends are aligned, so a real distance is even.
    static constexpr std::uintptr_t kNull = 1;

    void set(T* p) { offset_ = p ? reinterpret_cast<std::uintptr_t>(p) - reinterpret_cast<std::uintptr_t>(this) : kNull; }

    std::uintptr_t offset_ = kNull;  // wraps around for a target at a lower address, which is well defined
};
