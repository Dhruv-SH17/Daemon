#pragma once
#include <atomic>
#include <mutex>
#include <utility>

class Once {
public:
    template <class F>
    void call(F&& f) {
        // Pairs with the release below, so whatever f wrote is visible.
        if (done_.load(std::memory_order_acquire)) return;
        std::lock_guard lock(mutex_);
        // Another thread may have finished while this one waited. The mutex orders this load.
        if (done_.load(std::memory_order_relaxed)) return;
        std::forward<F>(f)();
        done_.store(true, std::memory_order_release);  // only reached if f didn't throw
    }

private:
    std::atomic<bool> done_{false};
    std::mutex mutex_;
};
