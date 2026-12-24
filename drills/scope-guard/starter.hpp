#pragma once
#include <utility>

template <class F>
class ScopeGuard {
public:
    explicit ScopeGuard(F f) {
        (void)f;  // TODO
    }

    ScopeGuard(ScopeGuard&& other) noexcept {
        (void)other;  // TODO
    }

    ~ScopeGuard() {
        // TODO
    }

    void dismiss() noexcept {
        // TODO
    }
};
