## Task

An exchange allows `rate` messages a second, with bursts of up to `burst`. Go over, and it may disconnect you. Write the limiter that sits in front of the connection.

A **token bucket** holds up to `burst` tokens and starts full. Tokens arrive steadily at `rate` a second. Each message needs a token.

```cpp
class TokenBucket {
public:
    TokenBucket(std::int64_t rate, std::int64_t burst);
    bool allow(std::int64_t now_ns, std::int64_t cost = 1);
};
```

## Requirements

- The bucket starts full. Its clock starts at the first call to `allow`.
- `allow` returns `true` and takes `cost` tokens if there are at least that many. Otherwise, it returns `false` and takes nothing.
- The bucket never holds more than `burst` tokens.
- Fractions of a token count. The result must be **exact**, however often `allow` is called. Don't use floating point.
- If `now_ns` is earlier than a previous call, treat it as no time passing.
- `rate` and `burst` are from 1 to 1,000,000, and `cost` is at least 1. `now_ns` is never negative, and the gap between calls can be anything up to the full range of `std::int64_t`.
- `allow` takes constant time, with no loop.

## Example

```cpp
TokenBucket b(10, 2);        // 10 a second is one every 100 ms
b.allow(0);                  // true
b.allow(0);                  // true
b.allow(0);                  // false
b.allow(99'999'999);         // false
b.allow(100'000'000);        // true
```
