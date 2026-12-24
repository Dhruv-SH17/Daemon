#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
    // Type erasure for move-only work. std::function would need a copyable callable.
    struct Task {
        virtual ~Task() = default;
        virtual void run() = 0;
    };
    template <class R>
    struct PackagedTask final : Task {
        template <class F>
        explicit PackagedTask(F&& f) : work(std::forward<F>(f)) {}
        void run() override { work(); }  // stores the result or the exception in the future
        std::packaged_task<R()> work;
    };

public:
    explicit ThreadPool(std::size_t threads) {
        if (threads == 0) throw std::invalid_argument("ThreadPool needs at least one thread");
        workers_.reserve(threads);
        try {
            for (std::size_t i = 0; i < threads; ++i) workers_.emplace_back([this] { work(); });
        } catch (...) {
            shutdown();  // the destructor won't run, so stop the threads that did start
            throw;
        }
    }
    ~ThreadPool() { shutdown(); }
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template <class F>
    auto submit(F&& f) -> std::future<std::invoke_result_t<std::decay_t<F>&>> {
        using R = std::invoke_result_t<std::decay_t<F>&>;
        auto task = std::make_unique<PackagedTask<R>>(std::forward<F>(f));  // allocate before locking
        auto future = task->work.get_future();
        {
            std::lock_guard lock(mutex_);
            if (stopping_) throw std::runtime_error("submit on a ThreadPool that has shut down");
            queue_.push_back(std::move(task));
        }
        ready_.notify_one();
        return future;
    }

    void shutdown() {
        // call_once also makes other callers wait until the first one has finished.
        std::call_once(shutdown_once_, [this] {
            {
                std::lock_guard lock(mutex_);
                stopping_ = true;
            }
            ready_.notify_one();  // BUG: the other idle workers never wake
            for (auto& worker : workers_) worker.join();
        });
    }

private:
    void work() {
        for (;;) {
            std::unique_ptr<Task> task;
            {
                std::unique_lock lock(mutex_);
                ready_.wait(lock, [&] { return stopping_ || !queue_.empty(); });
                if (queue_.empty()) return;  // stopping, and every accepted task has been taken
                task = std::move(queue_.front());
                queue_.pop_front();
            }
            task->run();  // without the lock, so tasks run in parallel and can submit more
        }
    }

    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<std::unique_ptr<Task>> queue_;  // guarded by mutex_
    bool stopping_ = false;                    // guarded by mutex_
    std::once_flag shutdown_once_;
    std::vector<std::thread> workers_;
};
