## Task

A venue only accepts certain lot sizes. Return the fewest orders that add up to exactly `qty`.

```cpp
int fewest_orders(const std::vector<int>& sizes, int qty);
```

## Requirements

- Each size can be used any number of times.
- Return 0 if `qty` is 0, and -1 if no combination adds up to `qty`.
- There are 0 to 50 sizes, from 1 to 2 x 10^9, in any order and possibly repeated. `qty` is from 0 to 100,000.
- O(sizes x qty).

## Example

```cpp
fewest_orders({1, 3, 4}, 6);  // 2: 3 + 3
fewest_orders({4, 6}, 9);     // -1
```
