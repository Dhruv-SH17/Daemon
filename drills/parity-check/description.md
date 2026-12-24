## Task

**Put-call parity** links the prices of a European call and put with the same strike and expiry, on a stock that pays no dividends:

```text
C - P = S - K * exp(-r * T)
```

If the market breaks it, there's a riskless profit. Real prices come with a bid (what you can sell at) and an ask (what you pay), so check whether a profit survives them.

```cpp
struct Quote { double bid; double ask; };
enum class Trade { none, conversion, reversal };
struct Result { Trade trade; double profit; };

Result check_parity(Quote call, Quote put, Quote stock, double strike, double rate, double expiry);
```

## The two trades

| Trade | Now | At expiry |
|---|---|---|
| **Conversion** | Buy the stock, buy the put, sell the call | You always sell the stock for `K` |
| **Reversal** | Sell the stock, sell the put, buy the call | You always buy the stock back for `K` |

## Requirements

- You buy at the ask and sell at the bid.
- `profit` is per share, in today's money. An amount `K` at expiry is worth `K * exp(-rate * expiry)` today.
- Return the trade whose profit is above `1e-9`, with that profit. If neither is, return `{Trade::none, 0}`. They can't both be, because no bid is above its ask.
- Ignore fees and the cost of borrowing the stock.

## Example

```cpp
// K = 100, rate 0: parity says C - P = S - 100
check_parity({6.0, 6.1}, {3.0, 3.1}, {101.9, 102.0}, 100, 0, 1);
// conversion: pay 102.0 + 3.1 - 6.0 = 99.1, receive 100. Profit 0.9
```
