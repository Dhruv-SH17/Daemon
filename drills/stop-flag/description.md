## Task

Write a guard that turns signals such as `SIGTERM` into a flag that the main loop can check.

```cpp
class StopOnSignal {
public:
    explicit StopOnSignal(std::initializer_list<int> signals);
    ~StopOnSignal();
    StopOnSignal(const StopOnSignal&) = delete;
    StopOnSignal& operator=(const StopOnSignal&) = delete;

    bool stopped() const;
    int signal_number() const;   // the first signal that arrived, or 0
};
```

## Requirements

- After any of the signals arrives, `stopped()` is `true` and stays `true`. The process doesn't die.
- The handler does nothing that isn't async-signal-safe.
- A blocking call such as `read` that is interrupted by one of the signals fails with `EINTR`, so that the loop can check the flag.
- The destructor restores the previous action of each signal. A new guard starts with the flag clear.
- Only one guard exists at a time. All signal numbers are valid and can be caught.

## Example

```cpp
StopOnSignal stop({SIGINT, SIGTERM});
while (!stop.stopped()) {
    ssize_t n = read(fd, buf, sizeof buf);
    if (n < 0 && errno == EINTR) continue;   // check the flag again
    handle(buf, n);
}
```
