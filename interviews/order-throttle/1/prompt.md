An exchange disconnects anyone who sends too many messages. When a strategy goes over the limit, its messages should wait instead of being lost. Write the queue between the strategy and the exchange.

```cpp
class Throttle {
public:
    Throttle(std::size_t limit, std::int64_t window);
    void push(std::uint64_t order);
    std::optional<std::uint64_t> next(std::int64_t now);
    std::size_t waiting() const;
};
```

- `push` adds a new order to the queue.
- The gateway calls `next` in a loop. It returns the order to send now, first in, first out, or `std::nullopt` if nothing is waiting or the limit doesn't allow it yet. What it returns counts as sent at `now`, and is no longer waiting.
- A message sent at time `t` counts while `now - t < window`. One may be sent if fewer than `limit` count at that moment.
- `limit` and `window` are more than 0. `now` is never negative and never goes down.

```cpp
Throttle t(2, 1000);
t.push(1); t.push(2); t.push(3);
t.next(0);      // 1
t.next(600);    // 2
t.next(999);    // nullopt
t.next(1000);   // 3: the message at 0 no longer counts
```
