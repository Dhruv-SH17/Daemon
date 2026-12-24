#pragma once
#include <condition_variable>
#include <cstddef>
#include <future>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>

class ThreadPool {
public:
    // Throws std::invalid_argument if threads is 0.
    explicit ThreadPool(std::size_t threads) {
        // TODO
        (void)threads;
    }

    // Does the same as shutdown().
    ~ThreadPool() {
        // TODO
    }
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Queues f() to run on a worker. The future receives its result or its exception.
    // Throws std::runtime_error if the pool has been shut down.
    template <class F>
    auto submit(F&& f) -> std::future<std::invoke_result_t<std::decay_t<F>&>> {
        // TODO
        (void)f;
        return {};
    }

    // Refuses new tasks, runs every task already accepted, then joins the workers.
    void shutdown() {
        // TODO
    }

private:
    // TODO: workers, a queue of tasks, and a flag
};
