## Task

Write the quoting function of a simple market maker: where to bid, where to offer and how many of each, given a fair price and the position already held.

```cpp
struct Params {
    double half_spread;         // distance from the centre to each quote, in ticks. Above 0
    double skew_per_unit;       // ticks to move the centre for each unit held. At least 0
    std::int64_t size;          // normal quantity on each side
    std::int64_t max_position;  // never risk holding more than this, long or short
};
struct Market { std::int64_t best_bid; std::int64_t best_ask; };
struct Quotes { std::int64_t bid, bid_qty, ask, ask_qty; };

Quotes make_quotes(const Params& p, double fair, std::int64_t position, Market market);
```

All prices are in ticks. `fair` can be between two ticks, but quotes can't.

## Requirements

1. **Skew.** `centre = fair - skew_per_unit * position`. When you hold too much, both quotes move down, so that you're more likely to sell and less likely to buy.
2. **Round away from the centre.** The bid is `centre - half_spread` rounded **down** to a tick. The ask is `centre + half_spread` rounded **up**.
3. **Don't cross the market.** You want to add to the book, not trade at once. Lower your bid to `best_ask - 1` if it's above that, and raise your ask to `best_bid + 1` if it's below that.
4. **Respect the limit.** The bid quantity is the smaller of `size` and what you can buy before reaching `max_position`. The ask quantity is the same for selling, down to `-max_position`. Neither is ever negative: past the limit, it's 0.

`position` may already be outside the limits. `best_bid` is always below `best_ask`, and prices may be negative.

## Example

```cpp
const Params p{1.5, 0.02, 10, 100};
make_quotes(p, 1000.0, 0, {998, 1002});   // bid 998 x 10, ask 1002 x 10
make_quotes(p, 1000.0, 50, {998, 1002});  // centre 999: bid 997 x 10, ask 1001 x 10
make_quotes(p, 1000.0, 95, {998, 1002});  // bid 996 x 5, ask 1000 x 10
```
