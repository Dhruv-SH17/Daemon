#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>

class WriterPriorityLock {
public:
    WriterPriorityLock() = default;
    WriterPriorityLock(const WriterPriorityLock&) = delete;
    WriterPriorityLock& operator=(const WriterPriorityLock&) = delete;

    void lock() {
        // TODO
    }

    bool try_lock() {
        return false;  // TODO
    }

    template <class Rep, class Period>
    bool try_lock_for(const std::chrono::duration<Rep, Period>& timeout) {
        (void)timeout;  // TODO
        return false;
    }

    void unlock() {
        // TODO
    }

    void lock_shared() {
        // TODO
    }

    bool try_lock_shared() {
        return false;  // TODO
    }

    void unlock_shared() {
        // TODO
    }

    // Called by the writer inside, which becomes a reader.
    void downgrade() {
        // TODO
    }

private:
    // TODO: the state, and the mutex that guards it
};
