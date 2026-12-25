## Task

This function works, but testing any of its rules needs a whole broker:

```cpp
void hedge(Broker& broker) {
    long pos = broker.position();
    if (pos > broker.limit() || pos < -broker.limit()) {
        long excess = pos > 0 ? pos - broker.limit() : pos + broker.limit();
        long qty = excess / 100 * 100;
        if (qty != 0) {
            if (qty > 0) broker.log("selling");
            else broker.log("buying");
            broker.send(-qty);
        }
    }
}
```

Split it in two, without changing what it does:

```cpp
// The order to send, or nothing. Buys are positive. It has no side effects.
std::optional<long> decide_hedge(long position, long limit);

// Reads from the broker, decides, then acts.
void hedge(Broker& broker);
```

`Broker` is given in the starter.

## Requirements

- `decide_hedge` gives the quantity that the old code would send, or `std::nullopt` where it wouldn't send. It's never an order for 0.
- `hedge` calls `log` then `send`, with the same values as before, and only when there's an order.
- `hedge` reads `position` and `limit` **once each**. Each is a network request, and the answer can change between two of them.
- Limits are 0 or more, and nothing overflows.

## Example

```cpp
decide_hedge(1250, 1000);   // -200: sell 200, as lots are of 100
decide_hedge(-1250, 1000);  // 200
decide_hedge(1050, 1000);   // nullopt: over by less than a lot
```
