## Prerequisites

**What you should already know**

- How to represent a graph as a list of edges
- Logarithms: log(a x b) = log(a) + log(b)

**What to study first**

- In Daemon: the lesson on [graphs](/learn/graphs), and its drill on Dijkstra's algorithm
- [Bellman-Ford](https://en.wikipedia.org/wiki/Bellman%E2%80%93Ford_algorithm): shortest paths when some weights are negative, and why n - 1 rounds are enough

## Task

Given exchange rates between currencies, find a loop of trades that makes a profit, or report that there is none.

```cpp
struct Quote {
    int from;
    int to;
    double rate;  // one unit of `from` buys this many units of `to`
};

std::vector<int> find_arbitrage(int n, const std::vector<Quote>& quotes);
```

## Requirements

- Return the currencies in the order you trade through them, each listed once. `{0, 1, 2}` means trading 0 to 1, 1 to 2, then 2 back to 0. A loop can have two currencies.
- Every trade in the loop must be one of the quotes, and the rates must multiply to **more than 1 + 10^-10**.
- Any such loop is accepted, starting from any of its currencies. It needn't be the most profitable.
- Return an empty list if there's no such loop.
- The loop may involve only some of the currencies, and there may be no way to reach it from the others.

## Constraints

- `n` is from 1 to 400, and currencies are numbered 0 to n - 1. There are up to 80,000 quotes.
- There's at most one quote for each ordered pair, and never from a currency to itself. Rates are from 10^-6 to 10^6.
- The inputs are never borderline. Either some loop multiplies to at least 1.0001, or every loop multiplies to at most 1 + 10^-12, where the excess is only rounding in the rates.

## Example

```cpp
// 1 unit of 0 buys 0.9 of 1, which buys 0.9 x 0.8 = 0.72 of 2, which buys 0.72 x 1.4 = 1.008 of 0
find_arbitrage(3, {{0, 1, 0.9}, {1, 2, 0.8}, {2, 0, 1.4}});  // {0, 1, 2}, {1, 2, 0} or {2, 0, 1}
find_arbitrage(2, {{0, 1, 2.0}, {1, 0, 0.5}});               // {}: you only get back what you started with
```

## Why this matters

It's a well-known question because it tests one key step: seeing that a problem about products is a shortest-path problem in disguise. In practice such gaps are tiny, last very briefly, and vanish after fees and the bid-ask spread. The same check is also used to confirm that a set of rates is consistent.
