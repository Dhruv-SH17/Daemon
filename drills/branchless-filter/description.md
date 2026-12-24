## Task

Copy every value below `limit` from `in` to `out`, in order, and return how many there were.

```cpp
std::size_t keep_below(std::span<const std::int32_t> in, std::int32_t limit, std::int32_t* out);
```

## Requirements

- `out` has room for `in.size()` values, and doesn't overlap `in`. Never write beyond that.
- Elements of `out` after the returned count can hold anything.
- With random values, half of them below the limit, be at least twice as fast as a loop with an `if`.

## Example

```cpp
std::int32_t in[] = {5, 1, 9, 3};
std::int32_t out[4];
keep_below(in, 5, out);  // returns 2, and out starts with 1, 3
```
