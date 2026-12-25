#pragma once
#include <coroutine>
#include <cstdint>
#include <exception>
#include <functional>
#include <list>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

template <class T = void>
class Task;

namespace detail {

// What every promise shares, whatever the result.
struct PromiseBase {
    std::coroutine_handle<> waiter = std::noop_coroutine();
    std::exception_ptr error;

    struct FinalAwaiter {
        bool await_ready() const noexcept { return false; }
        template <class P>
        std::coroutine_handle<> await_suspend(std::coroutine_handle<P> finished) const noexcept {
            return finished.promise().waiter;  // resumed in place of this coroutine, so the stack doesn't grow
        }
        void await_resume() const noexcept {}
    };

    std::suspend_always initial_suspend() const noexcept { return {}; }
    FinalAwaiter final_suspend() const noexcept { return {}; }
    void unhandled_exception() noexcept { error = std::current_exception(); }
};

template <class T>
struct Promise : PromiseBase {
    std::optional<T> result;

    Task<T> get_return_object();
    template <class U>
    void return_value(U&& value) { result.emplace(std::forward<U>(value)); }
    T take() {
        if (error) std::rethrow_exception(error);
        return std::move(*result);
    }
};
template <>
struct Promise<void> : PromiseBase {
    Task<void> get_return_object();
    void return_void() noexcept {}
    void take() {
        if (error) std::rethrow_exception(error);
    }
};

}  // namespace detail

template <class T>
class Task {
public:
    using promise_type = detail::Promise<T>;

    explicit Task(std::coroutine_handle<promise_type> frame) : frame_(frame) {}
    Task(Task&& other) noexcept : frame_(std::exchange(other.frame_, nullptr)) {}
    Task& operator=(Task&& other) noexcept {
        std::swap(frame_, other.frame_);
        return *this;
    }
    ~Task() {
        if (frame_) frame_.destroy();
    }

    auto operator co_await() && {
        struct Awaiter {
            std::coroutine_handle<promise_type> frame;

            bool await_ready() const noexcept { return false; }
            std::coroutine_handle<> await_suspend(std::coroutine_handle<> waiter) const noexcept {
                frame.promise().waiter = waiter;
                return frame;  // start the task
            }
            T await_resume() const { return frame.promise().take(); }
        };
        return Awaiter{frame_};
    }

private:
    std::coroutine_handle<promise_type> frame_;
};

template <class T>
Task<T> detail::Promise<T>::get_return_object() {
    return Task<T>(std::coroutine_handle<Promise>::from_promise(*this));
}
inline Task<void> detail::Promise<void>::get_return_object() {
    return Task<void>(std::coroutine_handle<Promise>::from_promise(*this));
}

class EventLoop {
public:
    EventLoop() = default;
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;
    ~EventLoop() {
        while (!roots_.empty()) roots_.front().destroy();  // each removes itself from the list
    }

    std::int64_t now() const { return now_; }

    auto sleep(std::int64_t ms) {
        struct Awaiter {
            EventLoop& loop;
            std::int64_t due;

            bool await_ready() const noexcept { return false; }
            void await_suspend(std::coroutine_handle<> h) const { loop.schedule(due, h); }
            void await_resume() const noexcept {}
        };
        return Awaiter{*this, now_ + ms};
    }

    void spawn(Task<void> task) { schedule(now_, run_root(std::move(task)).frame); }

    void run() {
        while (!queue_.empty()) {
            const Entry next = queue_.top();
            queue_.pop();
            now_ = next.due;
            next.frame.resume();
            if (error_) std::rethrow_exception(std::exchange(error_, nullptr));
        }
    }

private:
    struct Entry {
        std::int64_t due;
        std::uint64_t number;  // keeps entries with equal times in order
        std::coroutine_handle<> frame;
        bool operator>(const Entry& o) const { return due != o.due ? due > o.due : number > o.number; }
    };

    // Runs one spawned task. It's in roots_ for as long as its frame exists, and the frame owns the task.
    struct Root {
        struct promise_type {
            EventLoop& loop;
            std::list<std::coroutine_handle<>>::iterator at;

            promise_type(EventLoop& l, Task<void>&)
                : loop(l), at(l.roots_.insert(l.roots_.end(), std::coroutine_handle<promise_type>::from_promise(*this))) {}
            ~promise_type() { loop.roots_.erase(at); }

            Root get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
            std::suspend_always initial_suspend() noexcept { return {}; }
            std::suspend_never final_suspend() noexcept { return {}; }
            void return_void() noexcept {}
            void unhandled_exception() noexcept { loop.error_ = std::current_exception(); }
        };
        std::coroutine_handle<> frame;
    };
    Root run_root(Task<void> task) { co_await std::move(task); }

    void schedule(std::int64_t due, std::coroutine_handle<> frame) { queue_.push({due, count_++, frame}); }

    std::int64_t now_ = 0;
    std::uint64_t count_ = 0;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue_;
    std::list<std::coroutine_handle<>> roots_;
    std::exception_ptr error_;
};
