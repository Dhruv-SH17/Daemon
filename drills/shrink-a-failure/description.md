## Task

A random test has found a list of 4,000 messages that breaks an order book. Nobody can debug that. Reduce it to a short list that still fails.

```cpp
std::vector<int> shrink(std::vector<int> input,
                        const std::function<bool(const std::vector<int>&)>& fails);
```

`fails(list)` runs the code under test, and says whether that list breaks it.

## Requirements

- `fails(input)` is true to begin with. `fails` always gives the same answer for the same list.
- The result still fails, and is `input` with some items removed. The order is kept.
- The result is **minimal**: removing any single item from it makes `fails` false. It needn't be the shortest list that fails.
- Running `fails` is expensive. If exactly one item of 4,096 is to blame, call it at most 200 times.
- The empty list can fail too. Then it's the only minimal result.

## Example

If a list fails whenever it has a 3 somewhere before a 7:

```cpp
shrink({1, 3, 5, 5, 7, 2}, fails);  // {3, 7}
```
