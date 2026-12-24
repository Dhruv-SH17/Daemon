## Prerequisites

**What you should already know**

- `std::mutex` and `std::condition_variable`
- How a blocking queue with a close operation works
- Move-only types, and perfect forwarding

**What to study first**

- [`std::future`](https://en.cppreference.com/w/cpp/thread/future) and [`std::packaged_task`](https://en.cppreference.com/w/cpp/thread/packaged_task)
- [Type erasure](https://en.wikipedia.org/wiki/Type_erasure): storing callables of different types in one container
- [`std::invoke_result`](https://en.cppreference.com/w/cpp/types/result_of), for working out what a callable returns
- In Daemon: problem 15, Bounded Blocking Queue

## Task

Write a fixed-size **thread pool**. `submit` queues a callable, a worker thread runs it, and the caller gets a `std::future` for the result.

```cpp
class ThreadPool {
public:
    explicit ThreadPool(std::size_t threads);
    ~ThreadPool();  // the same as shutdown()

    template <class F>
    auto submit(F&& f) -> std::future<std::invoke_result_t<std::decay_t<F>&>>;

    void shutdown();
};
```

## Requirements

**Running tasks**

- `submit(f)` stores a copy of `f`, or moves it in if `f` is an rvalue. A worker later calls it with no arguments.
- Tasks may be **move-only**, for example a lambda that captures a `std::unique_ptr`. Results may be `void`, a reference, or a move-only type.
- If the task throws, the exception comes out of `future.get()`. The worker carries on with the next task.
- Tasks start in the order they were submitted. A pool of `N` threads can run `N` tasks at the same time.
- A task may call `submit` on its own pool.
- Destroying a future doesn't wait for its task.
- Idle workers sleep. They don't use the CPU.

**Shutting down**

- `shutdown()` refuses new tasks, runs every task that was already accepted, and joins the workers.
- `submit` throws `std::runtime_error` once shutdown has begun. If the two race, each task is either refused with that exception or accepted and run. It is never silently lost.
- Any thread outside the pool may call `shutdown()`, more than once, and several may call it at the same time. Every call returns only when all accepted tasks have finished and the workers have been joined.
- The destructor does the same as `shutdown()`.

## Constraints

- The constructor throws `std::invalid_argument` if `threads` is 0.
- A task never calls `shutdown()` on its own pool.
- No thread is using the pool when it is destroyed, apart from its own workers.
- Compile as C++20. `std::move_only_function` is C++23, so it isn't available.

## Example

```cpp
ThreadPool pool(2);
auto answer = pool.submit([] { return 6 * 7; });
auto failed = pool.submit([]() -> int { throw std::out_of_range("no such order"); });

answer.get();   // 42
failed.get();   // throws std::out_of_range

pool.shutdown();
pool.submit([] {});  // throws std::runtime_error
```

## Why this matters

Banks run pricing and risk calculations on pools like this. Trading systems keep them away from the critical path, but still use them for loading reference data, end-of-day work and backtests.

It's a popular interview exercise because one small class covers templates, type erasure, futures, condition variables and lifetime. Shutdown is where most answers go wrong, so expect detailed questions about it.
