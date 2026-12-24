The strategy now changes its prices all the time, and sends **ten times as many messages**. Most are out of date before they leave the queue.

```cpp
enum class Kind { New, Replace, Cancel };

struct Message {
    Kind kind;
    std::uint64_t order;
    std::int64_t price;   // 0 for a cancel
    bool operator==(const Message&) const = default;
};

void push(std::uint64_t order, std::int64_t price);      // now with a price
void replace(std::uint64_t order, std::int64_t price);
```

- `replace` changes the price of an order. If any message for the order is waiting, whether it's the new order or an earlier replace, that message takes the new price and **keeps its place**. Nothing is added to the queue.
- Otherwise a `Replace` message joins the back of the same queue as new orders.
- `cancel` drops whatever is waiting for the order. If that was the new order, nothing is sent and it returns `false`, as before. If it was a replace, or nothing was waiting, the exchange has the order, so a cancel is queued and it returns `true`.
- Cancels still go before everything else.
- `replace` is never called for an order that has been cancelled, or was never pushed.
- Neither `replace` nor `cancel` may look through the queue.
