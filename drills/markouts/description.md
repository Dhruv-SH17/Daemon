## Task

After you trade, does the price move your way or against you? A **markout** answers that: it's the profit per unit on a fill, measured against the mid price a fixed time later. Compute the average.

```cpp
enum class Side { buy, sell };
struct Fill { std::int64_t t_ns; Side side; double price; std::uint32_t qty; };
struct Mid { std::int64_t t_ns; double price; };  // the mid price from this time on

std::optional<double> average_markout(std::span<const Fill> fills, std::span<const Mid> mids,
                                      std::int64_t horizon_ns);
```

## Requirements

- For a fill at time `t`, let `m` be the mid price at `t + horizon_ns`: the last entry in `mids` whose time is at or before that.
- Its markout per unit is `m - price` for a buy, and `price - m` for a sell. Positive is good.
- Return the average over all the units traded, so weight each fill by its quantity.
- Leave out a fill if `t + horizon_ns` is later than the last entry in `mids`, because its result isn't known yet. Also leave it out if there's no entry at or before `t + horizon_ns`.
- If no fill counts, return `std::nullopt`.
- Both inputs are in time order, and several entries can have the same time. If several mids do, the last one counts. `horizon_ns` is at least 0.
- Take O(fills + mids) time. The tests include 200,000 of each.

## Example

```cpp
const std::vector<Mid> mids{{0, 100.0}, {10, 101.0}, {20, 99.0}};
const std::vector<Fill> fills{{2, Side::buy, 100.5, 10}, {6, Side::sell, 100.0, 30}};
average_markout(fills, mids, 10);
// buy: mid at 12 is 101, so +0.5. Sell: mid at 16 is 101, so -1.
// (0.5 * 10 - 1 * 30) / 40 = -0.625
```
