#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <utility>

template <class T>
class BlockingQueue {
public:
    explicit BlockingQueue(std::size_t capacity) : capacity_(capacity) {}
    BlockingQueue(const BlockingQueue&) = delete;
    BlockingQueue& operator=(const BlockingQueue&) = delete;

    bool push(T value) {
        {
            std::unique_lock lock(mutex_);
            not_full_.wait(lock, [&] { return closed_ || items_.size() < capacity_; });
            if (closed_ && items_.size() >= capacity_) return false;  // BUG: still accepts items when there's room
            items_.push_back(std::move(value));
        }
        not_empty_.notify_one();  // after unlocking, so the woken thread can take the mutex at once
        return true;
    }

    std::optional<T> pop() {
        std::optional<T> out;
        {
            std::unique_lock lock(mutex_);
            not_empty_.wait(lock, [&] { return closed_ || !items_.empty(); });
            if (items_.empty()) return out;  // closed and drained
            out.emplace(std::move(items_.front()));
            items_.pop_front();
        }
        not_full_.notify_one();
        return out;
    }

    void close() {
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
        }
        not_full_.notify_all();  // every waiter must recheck, not just one
        not_empty_.notify_all();
    }

    std::size_t size() const {
        std::lock_guard lock(mutex_);
        return items_.size();
    }

private:
    const std::size_t capacity_;
    mutable std::mutex mutex_;
    std::condition_variable not_full_;   // producers wait here
    std::condition_variable not_empty_;  // consumers wait here
    std::deque<T> items_;                // guarded by mutex_
    bool closed_ = false;                // guarded by mutex_
};
