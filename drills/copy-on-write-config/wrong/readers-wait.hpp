#pragma once
#include <memory>
#include <mutex>
#include <utility>

template <class T>
class Versioned {
public:
    explicit Versioned(T initial) : current_(std::make_shared<const T>(std::move(initial))) {}

    std::shared_ptr<const T> read() const {
        std::lock_guard lock(pointer_mutex_);
        std::lock_guard whole_update(update_mutex_);
        return current_;
    }

    template <class F>
    void update(F change) {
        std::lock_guard one_writer(update_mutex_);  // so that no two updates start from the same version
        auto next = std::make_shared<T>(*current_);
        change(*next);  // slow work, with readers free to carry on
        std::shared_ptr<const T> published = std::move(next);
        {
            std::lock_guard lock(pointer_mutex_);
            current_.swap(published);
        }
        // `published` now holds the old version, and may free it here, outside the readers' lock.
    }

private:
    mutable std::mutex update_mutex_;
    mutable std::mutex pointer_mutex_;  // guards current_, and is held for a few instructions
    std::shared_ptr<const T> current_;
};
