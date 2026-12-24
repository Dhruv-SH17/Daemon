## Task

A trader holds several option contracts on the same stock, all with the same expiry. Work out the profit at any final stock price, then the best and worst that can happen.

```cpp
enum class Kind { call, put, stock };

struct Leg {
    Kind kind;
    double strike;   // ignored for stock
    int qty;         // positive if bought, negative if sold
    double premium;  // price paid or received per unit. For stock, its price
};

double profit_at(std::span<const Leg> legs, double spot);

struct Extremes {
    std::optional<double> best;   // nullopt if the profit is unlimited
    std::optional<double> worst;  // nullopt if the loss is unlimited
};

Extremes extremes(std::span<const Leg> legs);
```

## Requirements

- At expiry, a call is worth `max(spot - strike, 0)`, a put is worth `max(strike - spot, 0)`, and stock is worth `spot`.
- `profit_at` is the sum over the legs of `qty * (value - premium)`. Ignore interest and contract multipliers.
- `extremes` gives the highest and lowest profit over every final price from 0 upwards. The price can't be negative, but it has no upper limit.
- With no legs, the profit is always 0.
- Strikes are positive. The tests allow an error of 1e-9, and use values that a `double` holds exactly.

## Example

```cpp
// A call spread: buy the 100 call for 5, sell the 110 call for 2.
const std::vector<Leg> spread{{Kind::call, 100, 1, 5}, {Kind::call, 110, -1, 2}};
profit_at(spread, 105);  // 2
extremes(spread);        // best 7, worst -3

const std::vector<Leg> short_call{{Kind::call, 100, -1, 5}};
extremes(short_call);    // best 5, worst nullopt
```
