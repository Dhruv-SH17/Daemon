## Task

A strategy mustn't trade on an old quote. This guard works, but testing it means sleeping, which is slow and fails at random on a busy computer:

```cpp
class StaleQuoteGuard {
public:
    explicit StaleQuoteGuard(std::chrono::milliseconds max_age) : max_age_(max_age) {}
    void on_quote() { last_ = std::chrono::steady_clock::now(); }
    bool fresh() const { return std::chrono::steady_clock::now() - last_ <= max_age_; }
    // ...
};
```

Change it so that the clock is passed in. Production code shouldn't have to mention one:

```cpp
class StaleQuoteGuard {
public:
    using Time = std::chrono::steady_clock::time_point;
    explicit StaleQuoteGuard(std::chrono::milliseconds max_age,
                             std::function<Time()> now = &std::chrono::steady_clock::now);
    void on_quote();
    bool fresh() const;
};
```

## Requirements

- `on_quote` records that a quote arrived now.
- `fresh` is true if the last quote is at most `max_age` old, including exactly `max_age`.
- `fresh` is false until the first quote. The old code gets this wrong if the clock reads close to zero, as it can soon after the computer starts.
- With no second argument, it uses `steady_clock`.

## Example

```cpp
StaleQuoteGuard::Time t{};
StaleQuoteGuard guard(100ms, [&] { return t; });
guard.on_quote();
t += 100ms;
guard.fresh();  // true
t += 1ms;
guard.fresh();  // false
```
