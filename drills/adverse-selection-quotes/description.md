## Task

A share is worth either `low` or `high`, and won't change. You make the market, and don't know which it is. Traders arrive one at a time, and each trades one share with you:

- With probability `informed`, the trader knows the value. They buy if it's `high`, and sell if it's `low`.
- Otherwise, they buy or sell at random, with probability 1/2 each.

Write a market maker whose prices break even on average, and that learns from each trade.

```cpp
class MarketMaker {
public:
    MarketMaker(double low, double high, double p_high, double informed);
    double fair() const;  // expected value of the share, given all trades so far
    double ask() const;   // expected value if the next trader buys
    double bid() const;   // expected value if the next trader sells
    void on_buy();        // a trader bought from you
    void on_sell();       // a trader sold to you
};
```

`p_high` is the probability, before any trades, that the share is worth `high`.

## Requirements

- `low < high`, `0 < p_high < 1` and `0 <= informed < 1`.
- Prices must be within `1e-6 × (high - low)` of the exact values, for up to 10,000 trades in any order. This includes thousands of buys followed by thousands of sells.
- Each function takes constant time.

## Example

```cpp
MarketMaker m(90, 110, 0.5, 0.3);
m.fair();  // 100
m.ask();   // 103
m.bid();   // 97
m.on_buy();
m.fair();  // 103
```
