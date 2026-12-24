## Task

How close are two doubles? One good measure is how many steps apart they are, where each step goes to the next value a `double` can hold. These steps are called **ulps**. Write three functions that get there through the bits.

```cpp
template <class T> T load(const std::byte* p);          // reads a T from any address
std::int64_t order_key(double x);
std::uint64_t ulp_distance(double a, double b);
```

## Requirements

- `load` reads the bytes of a trivially copyable `T` from `p`, which may be misaligned.
- `order_key` maps doubles to integers in the same order: `x < y` exactly when `order_key(x) < order_key(y)`. Neighbouring doubles have neighbouring keys. `0.0` and `-0.0` both give 0.
- `ulp_distance` is the difference between the two keys, as a positive number. It doesn't overflow, even for the largest and smallest doubles.
- Inputs are never NaN. Infinity is allowed.
- Don't use `reinterpret_cast`.

## Example

```cpp
ulp_distance(1.0, 1.0);          // 0
ulp_distance(0.1 + 0.2, 0.3);    // 1
order_key(-1.0) < order_key(1.0);  // true
```
