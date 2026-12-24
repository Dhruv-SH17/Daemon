## Prerequisites

**What you should already know**

- Union-find (disjoint-set union), with union by size
- A little algebra: rearranging a - b = d

**What to study first**

- In Daemon: the lesson on [graphs](/learn/graphs), and its drill on network groups
- [Disjoint-set data structure](https://en.wikipedia.org/wiki/Disjoint-set_data_structure)

## Task

A calendar spread quotes the **difference** between two futures prices, not the prices themselves. Given a stream of such quotes, answer what the difference between any two contracts must be.

```cpp
class SpreadNetwork {
public:
    explicit SpreadNetwork(std::size_t contracts);

    bool quote(std::size_t a, std::size_t b, std::int64_t diff);  // price(a) - price(b) == diff
    std::optional<std::int64_t> spread(std::size_t a, std::size_t b);  // price(a) - price(b), if known
};
```

## Requirements

- `quote` returns `true` and records the quote if it's new information, or agrees with what's already implied.
- `quote` returns `false` and changes nothing if it contradicts earlier quotes. So a contract quoted against itself is only accepted with a difference of 0.
- `spread` returns the difference implied by all the accepted quotes, directly or through any chain of them. It returns `std::nullopt` if they don't determine it.
- `spread(a, a)` is always 0.
- Both take O(log n) time or better, at least amortised, whatever the order of the quotes.

## Constraints

- Contracts are numbered 0 to n - 1, with n up to 200,000. There are up to 400,000 calls.
- `diff` is from -10^9 to 10^9 ticks.

## Example

```cpp
SpreadNetwork s(4);
s.quote(0, 1, 5);    // true: 0 trades 5 above 1
s.quote(1, 2, -2);   // true: 1 trades 2 below 2
s.spread(0, 2);      // 3
s.spread(2, 0);      // -3
s.quote(0, 2, 4);    // false: it must be 3
s.spread(0, 3);      // nullopt
```

## Why this matters

It's union-find with one addition, which is enough to stop people who only memorised the template. You have to work out what is stored, relative to what, and keep it true through each change. The same structure handles exchange rates (multiply instead of add), clock offsets between machines, and checking whether a set of constraints is consistent.
