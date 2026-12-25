## Prerequisites

- Promises, awaiters and handles: [Coroutines](/learn/coroutines)
- Do first: [A Lazy Generator](/problems/lazy-generator), which has the ownership without the waiting
- What an event loop is for: [I/O models and epoll](/learn/io-models-and-epoll)

## Task

Write `Task<T>`, a coroutine that another coroutine can wait for, and `EventLoop`, which runs tasks on one thread. The loop's clock is simulated: when every task is asleep, time jumps to the next one that wakes.

```cpp
template <class T = void>
class Task {                       // movable, not copyable
public:
    struct promise_type;
    auto operator co_await() &&;   // so: T x = co_await some_task();
};

class EventLoop {
public:
    std::int64_t now() const;              // milliseconds, starting at 0
    auto sleep(std::int64_t ms);           // co_await loop.sleep(5); with ms >= 0
    void spawn(Task<void> task);           // runs it as part of the loop
    void run();                            // until there's nothing left to do
};
```

## Requirements

**Task**

- Calling a task's function runs none of its body. It starts when it's awaited, and the coroutine that awaits it carries on when it finishes.
- `co_await` gives the `co_return` value, moved out of the task. `T` may be a type that can only be moved, and needs no default constructor.
- If the task throws, `co_await` throws the same exception.
- The `Task` object owns the frame. A task that is never awaited is freed without running.
- **No growing stack.** A task can await a million tasks one after another, where each finishes at once, without overflowing the stack. This is checked in an optimised build.

**EventLoop**

- `spawn` doesn't run anything by itself. The task starts from `run`. If `run` is already going, it starts at the current time, after everything that's already due.
- `sleep(ms)` always pauses, even for 0. The task carries on when the clock reaches `now() + ms`.
- Things that are due at the same time run in the order that they were asked for, by `spawn` or `sleep`.
- `run` returns when no task is ready or asleep. It can be called again after more tasks are spawned, and the clock carries on from where it was.
- If a spawned task throws, `run` throws that exception, at once. The other tasks aren't affected, and calling `run` again carries on with them.
- Destroying the loop frees the frames of all unfinished tasks. It doesn't run them.
- A loop can't be copied or moved.

## Constraints

- Everything is on one thread.
- A task is awaited at most once.
- Tasks don't outlive the loop.

## Example

```cpp
Task<int> quote(EventLoop& loop, int price, int delay) {
    co_await loop.sleep(delay);
    co_return price;
}
Task<> strategy(EventLoop& loop) {
    int a = co_await quote(loop, 100, 5);
    int b = co_await quote(loop, 101, 10);
    std::cout << a + b << " at " << loop.now() << '\n';
}
EventLoop loop;
loop.spawn(strategy(loop));
loop.run();   // 201 at 15
```

## Why this matters

Asynchronous code written as callbacks is hard to read, and errors get lost in it. Coroutines let a session that logs in, subscribes and then waits be written from top to bottom, with ordinary loops and `try`. Libraries such as Asio provide the types, but someone has to know what happens underneath when one of them hangs or leaks. A loop with a simulated clock is also how good systems test timeouts: an hour of waiting takes no time, and every run is the same.
