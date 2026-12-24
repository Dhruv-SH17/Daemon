#pragma once
#include <memory>
#include <mutex>
#include <utility>

template <class T>
class Versioned {
public:
    explicit Versioned(T initial) : current_(std::make_shared<T>(std::move(initial))) {}

    std::shared_ptr<const T> read() const {
        std::lock_guard lock(mutex_);
        return current_;
    }

    template <class F>
    void update(F change) {
        std::lock_guard lock(mutex_);
        change(*current_);
    }

private:
    mutable std::mutex mutex_;
    std::shared_ptr<T> current_;
};
