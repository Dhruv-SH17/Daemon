## Task

An instrumented program logs an event each time it enters or leaves a function. Work out each function's **self time**: the time it was running, without the functions it called.

```cpp
struct Event {
    int function;       // from 0 to n - 1
    bool enter;         // false means that it returned
    std::int64_t time;  // nanoseconds, never decreasing
};

std::vector<std::int64_t> self_times(int n, const std::vector<Event>& trace);
```

## Requirements

- The result has `n` entries. A function that never runs has 0.
- The trace comes from one thread. It starts with nothing running, and every exit matches the most recent open enter.
- Functions can call themselves, directly or indirectly.
- The trace may stop while functions are still open. Count time only up to the last event.
- Time when nothing is running belongs to nobody.

## Example

```cpp
// 0 enters at 0, calls 1 from 10 to 40, and returns at 50.
self_times(2, {{0, true, 0}, {1, true, 10}, {1, false, 40}, {0, false, 50}});   // {20, 30}
```
