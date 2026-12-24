#pragma once
#include <memory>
#include <mutex>
#include <utility>

template <class T>
class Versioned {
public:
    explicit Versioned(T initial) : current_(std::make_shared<T>(std::move(initial))) {}

    std::shared_ptr<const T> read() const {
        return current_;  // TODO
    }

    template <class F>
    void update(F change) {
        change(*current_);  // TODO: this changes the version that readers are using
    }

private:
    std::shared_ptr<T> current_;
};
