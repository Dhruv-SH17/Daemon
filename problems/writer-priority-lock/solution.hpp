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
        std::unique_lock guard(mutex_);
        ++waiting_writers_;
        writers_.wait(guard, [&] { return free_for_writer(); });
        --waiting_writers_;
        writer_inside_ = true;
    }

    bool try_lock() {
        std::lock_guard guard(mutex_);
        if (!free_for_writer()) return false;
        writer_inside_ = true;
        return true;
    }

    template <class Rep, class Period>
    bool try_lock_for(const std::chrono::duration<Rep, Period>& timeout) {
        std::unique_lock guard(mutex_);
        ++waiting_writers_;
        const bool entered = writers_.wait_for(guard, timeout, [&] { return free_for_writer(); });
        --waiting_writers_;
        if (entered) writer_inside_ = true;
        else if (free_for_reader()) readers_.notify_all();  // this thread was all that held them back
        return entered;
    }

    void unlock() {
        std::lock_guard guard(mutex_);
        writer_inside_ = false;
        wake_next();
    }

    void lock_shared() {
        std::unique_lock guard(mutex_);
        readers_.wait(guard, [&] { return free_for_reader(); });
        ++readers_inside_;
    }

    bool try_lock_shared() {
        std::lock_guard guard(mutex_);
        if (!free_for_reader()) return false;
        ++readers_inside_;
        return true;
    }

    void unlock_shared() {
        std::lock_guard guard(mutex_);
        if (--readers_inside_ == 0) wake_next();
    }

    // Called by the writer inside, which becomes a reader.
    void downgrade() {
        std::lock_guard guard(mutex_);
        writer_inside_ = false;
        readers_inside_ = 1;  // in the same critical section, so no writer can get in between
        if (free_for_reader()) readers_.notify_all();
    }

private:
    // The caller of each of these holds mutex_.
    bool free_for_writer() const { return !writer_inside_ && readers_inside_ == 0; }
    bool free_for_reader() const { return !writer_inside_ && waiting_writers_ == 0; }
    void wake_next() {
        if (waiting_writers_ > 0) writers_.notify_one();
        else readers_.notify_all();
    }

    std::mutex mutex_;  // guards the fields below, and is never held while a caller is inside
    std::condition_variable readers_, writers_;
    int readers_inside_ = 0;
    int waiting_writers_ = 0;
    bool writer_inside_ = false;
};
