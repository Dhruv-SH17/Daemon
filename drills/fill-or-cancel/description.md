## Task

One thread cancels an order while others are filling it. Every share must be either filled or cancelled, never both. Write it with **one** atomic and no locks.

```cpp
enum class Status { Live, Filled, Cancelled };

class LiveOrder {
public:
    explicit LiveOrder(std::uint32_t qty);
    std::uint32_t fill(std::uint32_t qty);  // returns how much was filled
    std::uint32_t cancel();                 // returns how much was cancelled
    Status status() const;
    std::uint32_t remaining() const;        // 0 unless Live
};
```

## Requirements

- `fill(qty)` fills as much as it can, up to `qty`, and returns that amount. It returns 0 if the order isn't live.
- `cancel()` cancels everything that remains and returns that amount. It returns 0 if the order isn't live, and then changes nothing.
- An order with nothing left to fill is `Filled`. It becomes `Cancelled` only if a `cancel` returned more than 0.
- Any thread may call any function at any time. For one order, all the fills plus the cancel add up to the original quantity.

Quantities are from 1 to 2,147,483,647.

## Example

```cpp
LiveOrder o(100);
o.fill(30);      // 30
o.cancel();      // 70, status is Cancelled
o.fill(10);      // 0
o.cancel();      // 0
```
