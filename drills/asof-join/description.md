## Task

An as-of join is the everyday query of market data analysis: for each trade, find the **latest quote at or before** it. Write it for one symbol.

```cpp
struct Trade { std::int64_t time; std::int64_t price; };
struct Quote { std::int64_t time; std::int64_t bid, ask; };

struct Joined {
    Trade trade;
    std::optional<Quote> quote;   // empty if no quote came first
};

std::vector<Joined> asof_join(const std::vector<Trade>& trades, const std::vector<Quote>& quotes);
```

## Requirements

- Both inputs are sorted by time, and times can repeat.
- A quote with the same time as the trade counts. If several quotes have the same time, use the last of them in the list.
- Return one row for each trade, in the original order.
- Take O(trades + quotes) time.

## Example

```cpp
asof_join({{5, 100}, {10, 101}, {30, 102}}, {{10, 99, 101}, {20, 100, 102}});
// trade at 5:  no quote
// trade at 10: the quote from 10
// trade at 30: the quote from 20
```
