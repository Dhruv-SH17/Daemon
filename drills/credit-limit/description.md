## Task

Several strategies draw on one credit limit. Write the check that runs before every order.

```cpp
class CreditLimit {
public:
    explicit CreditLimit(std::int64_t limit);
    bool try_reserve(std::int64_t amount);  // all or nothing
    void release(std::int64_t amount);      // gives back what was reserved
    std::int64_t available() const;
};
```

## Requirements

- `try_reserve` takes the whole amount and returns `true`, or takes nothing and returns `false`.
- `available()` is **never negative**, even for an instant.
- A request is refused only if there really wasn't enough credit at some moment during the call. One thread's failed attempt mustn't make another thread's request fail.
- Any thread may call any function at any time. No locks.

`limit` is at least 0 and `amount` is at least 1. Callers release only what they reserved.

## Example

```cpp
CreditLimit credit(1000);
credit.try_reserve(700);   // true
credit.try_reserve(400);   // false: 300 left
credit.try_reserve(300);   // true
credit.release(700);
credit.available();        // 700
```
