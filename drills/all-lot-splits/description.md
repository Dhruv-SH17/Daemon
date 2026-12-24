## Task

List every way to split an order into allowed lot sizes.

```cpp
std::vector<std::vector<int>> all_splits(std::vector<int> sizes, int qty);
```

## Requirements

- Each size can be used any number of times. The sizes are positive and all different, but in any order.
- `{50, 100}` and `{100, 50}` are the same split. List it once, smallest lot first.
- List the splits in lexicographic order, which is how `<` compares vectors.
- `qty` is at least 1. Return an empty list if there's no way to do it. There are never more than 200,000 splits.
- Stop as soon as a branch can't succeed.

## Example

```cpp
all_splits({200, 50, 100}, 200);
// {{50, 50, 50, 50}, {50, 50, 100}, {100, 100}, {200}}
```
