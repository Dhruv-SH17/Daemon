## Task

To measure memory latency, each load must depend on the one before. The usual way is to follow a chain of indices in random order: `i = next[i]`. Write the function that builds the chain, and the one that follows it.

```cpp
std::vector<std::uint32_t> make_chain(std::size_t n, std::mt19937_64& rng);
std::uint32_t follow(const std::vector<std::uint32_t>& next, std::size_t steps);
```

## Requirements

- `make_chain` returns `n` indices that form **one single cycle**: starting anywhere and following `next`, you visit every slot once and arrive back after exactly `n` steps.
- The order is random, and depends on `rng`. A chain that walks through memory in order would be prefetched, and wouldn't measure latency.
- `follow` starts at index 0, takes `steps` steps, and returns the index where it ends.
- `n` is at least 1 and fits in 32 bits. With `n == 1`, the chain is `{0}`.

## Example

```cpp
follow({2, 0, 1}, 0);  // 0
follow({2, 0, 1}, 1);  // 2
follow({2, 0, 1}, 2);  // 1
follow({2, 0, 1}, 3);  // 0, back at the start
```
