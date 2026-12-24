#pragma once
#include <condition_variable>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class MailSlot {
public:
    // Waits while the slot is full.
    void put(T value) {
        slot_.emplace(std::move(value));  // TODO
    }

    // Waits while the slot is empty.
    T take() {
        T out = std::move(slot_.value());  // TODO
        slot_.reset();
        return out;
    }

private:
    std::optional<T> slot_;
};
