A **coroutine** is a function that can pause in the middle and carry on later. It lets code that waits, such as a session that logs in and then subscribes, be written from top to bottom instead of as a set of callbacks. C++20 provides the machinery and very few ready-made types, so interviewers ask how it works underneath.

## What makes a coroutine

A function is a coroutine if its body uses one of these:

| Keyword | Meaning |
|---|---|
| `co_yield x` | Hand a value to the caller, and pause |
| `co_await x` | Wait for `x`, pausing if it isn't ready |
| `co_return x` | Finish, with a result |

C++23 has one useful type to start with:

```cpp
std::generator<long> ladder(long best, long tick) {
    for (long p = best;; p -= tick) co_yield p;
}

for (long p : ladder(100, 5) | std::views::take(3)) std::cout << p << ' ';   // 100 95 90
```

The loop never ends, but it only runs as far as the caller asks.

## The frame

An ordinary function keeps its local variables on the stack, and they go when it returns. A coroutine has to keep them while it's paused. So they live in a **coroutine frame**, usually allocated with `new`. The frame holds:

- a copy of each parameter
- the local variables that are needed after a pause
- the place to carry on from
- the **promise**, described below

A tiny coroutine's frame was 32 bytes with g++ 15. One with a 1,000 byte local array was about 1,040. The compiler is allowed to avoid the allocation if it can see the coroutine's whole life, but don't rely on it.

A `std::coroutine_handle` is a pointer to the frame. `resume()` carries on, `done()` asks whether it has reached the end, and `destroy()` frees it. The handle owns nothing, like a raw pointer.

These coroutines are **stackless**. Only the coroutine's own frame is kept, so it can't pause from inside an ordinary function that it calls.

## The promise

The **promise** is how you decide what the coroutine does at each stage. The compiler finds it through the return type, as `ReturnType::promise_type`, and calls:

| Function | Decides |
|---|---|
| `get_return_object` | What the caller receives |
| `initial_suspend` | Whether to run at once, or wait to be started |
| `yield_value` | What `co_yield` does |
| `return_void` or `return_value` | What `co_return` does |
| `unhandled_exception` | What to do with an exception that leaves the body |
| `final_suspend` | Whether to pause at the end, or free the frame |

Here's a whole generator of `int`, without the iterator:

```cpp
class Counter {
public:
    struct promise_type {
        int value = 0;
        Counter get_return_object() {
            return Counter(std::coroutine_handle<promise_type>::from_promise(*this));
        }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(int v) noexcept { value = v; return {}; }
        void return_void() {}
        void unhandled_exception() { throw; }
    };
    explicit Counter(std::coroutine_handle<promise_type> h) : h_(h) {}
    Counter(const Counter&) = delete;
    ~Counter() { h_.destroy(); }

    bool next() { h_.resume(); return !h_.done(); }
    int value() const { return h_.promise().value; }

private:
    std::coroutine_handle<promise_type> h_;
};
```

`suspend_always` means pause, and `suspend_never` means carry on. Note `final_suspend`. If it doesn't pause, the frame is freed at the end, and `done()` would read freed memory. So a type that looks at the coroutine afterwards must pause there, and then call `destroy()` itself.

## Awaiting

`co_await x` needs an **awaiter**, an object with three functions:

1. `await_ready()`: is there nothing to wait for? If so, don't pause.
2. `await_suspend(handle)`: we've paused. Arrange for someone to call `handle.resume()` later, such as a timer or a socket.
3. `await_resume()`: we're going again. What it returns is the value of the whole expression.

The awaiter lives in the paused coroutine's frame. That gives you storage for free, for example as a node in a list of waiters. It also means that the awaiter may be gone as soon as you call `resume()`.

`await_suspend` can return the handle of another coroutine to switch to it directly. This is **symmetric transfer**. Calling `resume()` instead nests one call inside another. A loop that awaits a million tasks which finish at once can then overflow the stack.

## A scheduler

A scheduler is a queue of handles:

```cpp
while (!ready.empty()) {
    auto job = ready.front();
    ready.pop_front();
    job.resume();
    if (job.done()) job.destroy();
    else ready.push_back(job);
}
```

Add timers and [epoll](/learn/io-models-and-epoll), and it's an event loop. The jobs share one thread, so they need no locks between pauses. A switch costs nanoseconds, against a microsecond or more for a [thread switch](/learn/context-switching). But they must cooperate: one job that computes for 5 ms holds up all the others.

## Lifetime traps

Most coroutine bugs are one of these.

**Reference parameters.** The frame copies each parameter, but a copied reference is still a reference:

```cpp
std::generator<std::string> fields(const std::string& message);

auto g = fields(read_message());   // the temporary dies at the end of this line
for (auto&& f : g) ...             // reads freed memory
```

Take parameters by value, unless the caller always waits for the coroutine to finish. `std::string_view` and `std::span` are references too.

**Lambdas with captures.** The captures are in the lambda object, not in the frame. If the lambda is destroyed while the coroutine is paused, they've gone. Pass values as parameters instead.

**Locks held over a pause.** The coroutine may pause for a long time with a mutex locked. It may also carry on in a different thread, and unlocking a `std::mutex` from another thread is undefined behaviour.

**Nobody owns the frame.** A handle that's lost is a leak. Put it in a class with a destructor.

## Where they fit

They suit gateways, sessions, replay tools and tests, where the waiting is long compared with a resume. On the hottest path, people usually prefer a plain loop that polls. A resume is an indirect call that's hard to inline, and the frame may be allocated.

## Common mistakes

- **Expecting a call to run the body.** With `initial_suspend` returning `suspend_always`, nothing happens until the first resume.
- **Using the awaiter after `resume()`.**
- **Losing exceptions** in an empty `unhandled_exception`.
- **Resuming a finished coroutine.** It's undefined behaviour, so check `done()`.

## In an interview

Be ready to say where the state lives, who frees it, and what happens at a `co_await`. Then name a trap before you're asked.

"The compiler moves the locals into a heap frame, and the promise type decides what happens at each pause. I take parameters by value, because the frame would only keep a reference."
