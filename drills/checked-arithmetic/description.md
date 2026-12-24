## Task

A risk check multiplies price by quantity and adds the result to a running total. If that overflows, the check must refuse rather than carry on with nonsense.

```cpp
std::optional<std::int64_t> checked_add(std::int64_t a, std::int64_t b);
std::optional<std::int64_t> checked_mul(std::int64_t a, std::int64_t b);
```

## Requirements

- Return the exact result if it fits in 64 bits, and otherwise an empty optional.
- No undefined behaviour for any input. The tests run with UBSan.
- Use plain 64-bit comparisons: no compiler built-ins, `__int128` or floating point.

## Example

```cpp
checked_add(2, 3);                  // 5
checked_add(INT64_MAX, 1);          // empty
checked_mul(INT64_MIN, -1);         // empty
checked_mul(INT64_MIN, 1);          // INT64_MIN
```
