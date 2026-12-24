## Task

Clients send baskets as lists of symbols, in any order. Give each basket a group number, so that two baskets have the same number exactly when they hold the same symbols the same number of times.

```cpp
std::vector<int> group_baskets(const std::vector<std::vector<std::string>>& baskets);
```

## Requirements

- `result[i]` is the group of `baskets[i]`. Groups are numbered 0, 1, 2 and so on, in order of first appearance.
- Order within a basket doesn't matter, but repeats do: `{A, A, B}` and `{A, B}` are different.
- A basket can be empty. All empty baskets are in the same group.
- Up to 50,000 baskets, holding up to 200,000 symbols in total. Symbols are 1 to 8 capital letters.
- Don't compare every pair of baskets.

## Example

```cpp
group_baskets({{"IBM", "MSFT"}, {"AAPL"}, {"MSFT", "IBM"}});  // {0, 1, 0}
```
