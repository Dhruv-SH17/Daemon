## Task

This time you write the tests, not the code. `round_to_tick` moves a price onto a multiple of the tick size, so that the order never becomes more aggressive:

- A **buy** rounds down, to the largest multiple of `tick` that isn't above `price`.
- A **sell** rounds up, to the smallest multiple of `tick` that isn't below `price`.

Several versions of it are waiting. Two are correct, and six have a bug. Write checks that accept the correct ones and catch each broken one.

```cpp
enum class Side { buy, sell };

// round(price, tick, side) calls the version being tested.
void check_rounder(auto round, auto& expect);
```

`price`, `tick` and the result are `std::int64_t`. `round` can be called as often as you like.

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the version is rejected. The text is shown if you reject a correct version.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the version.

## Requirements

- Prices run from -10^12 to 10^12, and can be negative, as the price of a spread can.
- Ticks run from 1 to 1,000,000.
- Don't test anything outside those ranges. The rule says nothing about it, so a correct version may do anything.

## Example

```cpp
expect(round(103, 5, Side::buy) == 100, "a buy rounds down");
```
