## Task

Write these five functions without any branches.

```cpp
constexpr std::int32_t  pick(bool take_a, std::int32_t a, std::int32_t b);  // a if take_a, else b
constexpr std::int32_t  smaller(std::int32_t a, std::int32_t b);
constexpr std::int32_t  larger(std::int32_t a, std::int32_t b);
constexpr std::uint32_t magnitude(std::int32_t x);                          // |x|
constexpr int           sign(std::int32_t x);                               // -1, 0 or 1
```

## Requirements

- Don't use `if`, `?:`, `&&`, `||`, `switch`, `goto` or loops, and don't use `std::min`, `std::max`, `std::clamp` or `std::abs`. Comparisons are fine, as they give a value.
- They must work for every input. `magnitude` returns an unsigned value so that the lowest `int32_t` has an answer.
- No undefined behaviour, such as signed overflow.

## Example

```cpp
pick(true, 5, 9);     // 5
smaller(-3, 4);       // -3
magnitude(-7);        // 7
sign(-7);             // -1
```
