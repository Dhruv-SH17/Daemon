## Task

Write the risk gate that every order passes through before it goes to the exchange.

```cpp
struct Limits { std::int64_t max_quantity, max_notional, max_position; };
enum class Side { Buy, Sell };
struct Order { std::uint64_t id; Side side; std::int64_t price; std::int64_t quantity; };
enum class Verdict { Accepted, Halted, Invalid, TooLarge, TooMuchNotional, PositionLimit };

class RiskGate {
public:
    explicit RiskGate(Limits limits);
    Verdict check(const Order& o);
    bool on_fill(std::uint64_t id, std::int64_t quantity);
    bool on_cancel(std::uint64_t id);
    void halt();
    std::int64_t position() const;   // bought minus sold
};
```

## Requirements

`check` returns the first of these that applies:

1. `Halted`, once `halt` has been called.
2. `Invalid`, if the price or quantity isn't above 0, or an **open** order has the same id.
3. `TooLarge`, if the quantity is above `max_quantity`.
4. `TooMuchNotional`, if price times quantity is above `max_notional`.
5. `PositionLimit`, if the position could go beyond `max_position` in either direction, supposing that this order and **every open order on the same side** filled completely, and nothing on the other side did.
6. `Accepted`. The order is now open.

Also:

- `on_fill` changes the position and reduces the order's open quantity. The order closes when nothing is left. `on_cancel` closes an order and releases what's left of it.
- Both return `false`, and change nothing, if the id isn't open. So does `on_fill` if the quantity isn't above 0 or is more than what's left.
- Fills and cancels are still handled after `halt`.
- Prices, quantities and limits are below 2^31.
- Each function takes O(1) time on average.

## Example

```cpp
RiskGate g({100, 1'000'000, 150});
g.check({1, Side::Buy, 50, 100});    // Accepted
g.check({2, Side::Buy, 50, 100});    // PositionLimit: it could reach 200
g.check({3, Side::Sell, 50, 100});   // Accepted: the worst case is -100
g.on_fill(1, 40);                    // the position is 40, with 60 still open
g.on_cancel(1);                      // the 60 are released
```
