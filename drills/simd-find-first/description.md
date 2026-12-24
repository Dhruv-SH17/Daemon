## Task

Return the index of the first price above a limit, using AVX2.

```cpp
std::size_t first_above(const std::int32_t* prices, std::size_t n, std::int32_t limit);
```

## Requirements

- Return the lowest `i` with `prices[i] > limit`, or `n` if there is none.
- The prices aren't sorted, and can be negative.
- `prices` can have any alignment that's valid for an `int32_t`, and `n` can be anything, including 0.
- Never read outside the array.
- When the match is near the end of 4,096 prices, be at least twice as fast as a loop that checks one at a time.

The code is compiled with `-mavx2`.

## Example

```cpp
std::int32_t p[] = {100, 99, 103, 101, 104};
first_above(p, 5, 101);  // 2
first_above(p, 5, 200);  // 5: none
```
