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
        {
            std::unique_lock lock(mutex_);
            now_empty_.wait(lock, [&] { return !slot_.has_value(); });
            slot_.emplace(std::move(value));
        }
        now_full_.notify_one();
    }

    // Waits while the slot is empty.
    T take() {
        std::unique_lock lock(mutex_);
        while (!slot_.has_value()) {
            lock.unlock();
            lock.lock();
        }
        T out = std::move(*slot_);
        slot_.reset();
        lock.unlock();
        now_empty_.notify_one();
        return out;
    }

private:
    std::mutex mutex_;  // guards slot_
    std::condition_variable now_full_;
    std::condition_variable now_empty_;
    std::optional<T> slot_;
};
