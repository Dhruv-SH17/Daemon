## Task

A **latch** starts at a number and counts down. Threads can wait for it to reach zero. It's used once: when it reaches zero, it stays open.

```cpp
class CountdownLatch {
public:
    explicit CountdownLatch(int count);
    void count_down();        // never waits for other threads to arrive
    void wait();              // returns once the count is zero
    void arrive_and_wait();   // count_down, then wait
};
```

## Requirements

- When the count reaches zero, **every** waiting thread continues.
- `wait` returns at once if the count is already zero.
- Everything a thread wrote before `count_down` is visible to a thread after its `wait` returns.
- Waiting threads sleep.

`count` is at least 0. `count_down` and `arrive_and_wait` are called `count` times in total. Use a mutex and a condition variable, not the standard latch, barrier, semaphores or futures.

## Example

```cpp
CountdownLatch loaded(2);
std::thread a([&] { load_symbols(); loaded.count_down(); });
std::thread b([&] { load_limits();  loaded.count_down(); });
loaded.wait();      // returns once both have loaded
start_trading();
```
