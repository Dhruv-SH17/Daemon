#pragma once
#include <memory>
#include <utility>

template <class T>
class Rc {
public:
    Rc() noexcept = default;

    // TODO: copy, move, assign, destroy

    T* get() const noexcept { return nullptr; }          // TODO
    T& operator*() const noexcept { return *get(); }
    T* operator->() const noexcept { return get(); }
    long use_count() const noexcept { return 0; }        // TODO

private:
    void* block_ = nullptr;  // TODO: a pointer to your block
};

template <class T, class... Args>
Rc<T> make_rc(Args&&... args) {
    ((void)args, ...);
    return Rc<T>();  // TODO
}
