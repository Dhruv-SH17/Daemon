## Task

Write a timer that measures the scope it lives in and adds the elapsed nanoseconds to a total. The clock is a template parameter, so that tests can supply a fake one.

```cpp
template <class Clock = std::chrono::steady_clock>
class ScopedTimer {
public:
    explicit ScopedTimer(std::int64_t& total_ns);  // starts timing
    ~ScopedTimer();                                // records, unless already stopped
    void stop();                                   // records now
};
```

## Requirements

- Recording **adds** the elapsed time to `total_ns`, in nanoseconds. Many timers can share one total.
- Each timer records at most once. Calling `stop` again, or destroying a stopped timer, does nothing.
- It records even if the scope is left by an exception.
- It can be move-constructed. The new timer keeps the original start time, and the old one records nothing. Copying, and both kinds of assignment, must not compile.
- `Clock::duration` may be in any unit.

## Example

```cpp
std::int64_t total = 0;
{ ScopedTimer t(total); work(); }   // total == time spent in work()
{ ScopedTimer t(total); work(); }   // total == time spent in both calls
```
