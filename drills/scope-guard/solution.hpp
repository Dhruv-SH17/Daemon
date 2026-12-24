#pragma once
#include <utility>

template <class F>
class ScopeGuard {
public:
    explicit ScopeGuard(F f) : f_(std::move(f)) {}

    ScopeGuard(ScopeGuard&& other) noexcept
        : f_(std::move(other.f_)), active_(std::exchange(other.active_, false)) {}

    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;

    ~ScopeGuard() {
        if (active_) f_();
    }

    void dismiss() noexcept { active_ = false; }

private:
    F f_;
    bool active_ = true;
};
