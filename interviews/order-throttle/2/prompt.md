Yesterday the market moved, the strategy tried to cancel everything, and the cancels sat behind thousands of new orders. **Cancels have to go first.**

```cpp
enum class Kind { New, Cancel };

struct Message {
    Kind kind;
    std::uint64_t order;
    bool operator==(const Message&) const = default;
};

bool cancel(std::uint64_t order);
std::optional<Message> next(std::int64_t now);   // was std::optional<std::uint64_t>
```

- If the order is still waiting in this queue, `cancel` drops it, sends nothing, and returns `false`. The id can then be pushed again, and joins the back of the queue.
- Otherwise the order has already gone to the exchange, so a cancel message waits to be sent, and `cancel` returns `true`.
- `next` returns every waiting cancel before any new order. Cancels keep their own order, and so do new orders. Both kinds count towards the limit.
- `waiting` counts both kinds, but not dropped orders.
- An order that's waiting isn't pushed again, and each order that was sent is cancelled at most once.
- There can be **100,000 orders waiting**, and `cancel` must not look through them all.
