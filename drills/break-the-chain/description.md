## Task

Write a dot product that is faster than the textbook loop, in plain C++.

```cpp
double dot(const double* a, const double* b, std::size_t n);
```

It returns `a[0] * b[0] + a[1] * b[1] + ...`, or 0 if `n` is 0.

## Requirements

- You may add the products in any order. The tests use small whole numbers, for which every order gives the exact result.
- Never read past the end of either array.
- With 2,048 elements, be at least 1.7 times as fast as a loop with a single total. The code is compiled at `-O2`, without `-ffast-math`.

## Example

```cpp
double a[] = {1, 2, 3}, b[] = {4, 5, 6};
dot(a, b, 3);  // 32
```
