## Task

Measure the context switches that the calling thread makes while it runs a function.

```cpp
struct Switches {
    long voluntary;    // the thread blocked or yielded
    long involuntary;  // the scheduler took the CPU away
};

template <class F>
Switches count_switches(F&& f);
```

## Requirements

- Call `f()` exactly once, on the calling thread.
- Count only this thread's switches, and only those made during the call.
- Use the kernel's own counters, through `getrusage`.

## Example

```cpp
Switches s = count_switches([] {
    for (int i = 0; i < 5; ++i) usleep(1000);
});
// s.voluntary is at least 5: each sleep gives up the CPU
```
