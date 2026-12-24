## Task

Exchanges limit how many messages you may send, and your own risk checks limit it further, in case a strategy goes wrong. Write the check that runs before each order.

```cpp
class RateLimiter {
public:
    RateLimiter(std::size_t max_orders, std::int64_t window_ns);
    bool allow(std::int64_t now_ns);
};
```

## Requirements

- `allow` returns `true` if the order may be sent, and counts it. Otherwise it returns `false`, and the order doesn't count.
- An order sent at time `t` counts against the limit while `now - t < window_ns`. From `t + window_ns` on, it doesn't.
- An order is allowed if fewer than `max_orders` count at that moment. So no more than `max_orders` are ever sent within any span of time shorter than `window_ns`, wherever it starts.
- `allow` takes O(1) time in the worst case, and never allocates.
- `max_orders` and `window_ns` are at least 1. Times never go down, and may be 0.

## Example

```cpp
RateLimiter r(2, 1000);
r.allow(0);     // true
r.allow(900);   // true
r.allow(950);   // false: two in the last 1000 ns
r.allow(1000);  // true: the order at 0 no longer counts
r.allow(1500);  // false: 900 and 1000 still count
```
