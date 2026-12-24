## Prerequisites

**What you should already know**

- How to multiply two matrices by hand
- That a 2D matrix can be stored row by row in one array
- That the CPU loads memory in 64-byte lines

**What to study first**

- [Locality of reference](https://en.wikipedia.org/wiki/Locality_of_reference), in space and in time
- [Row-major order](https://en.wikipedia.org/wiki/Row-_and_column-major_order)
- [Loop interchange](https://en.wikipedia.org/wiki/Loop_interchange) and [loop tiling](https://en.wikipedia.org/wiki/Loop_nest_optimization). The examples come close to the answer, so try it first

## Task

Multiply two square matrices, and make good use of the CPU caches.

```cpp
void multiply(const double* a, const double* b, double* c, std::size_t n);
```

Each matrix is `n` x `n` and stored row by row, so element (i, j) of `a` is `a[i * n + j]`. Compute `c = a * b`, where

`c[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + ... + a[i][n-1] * b[n-1][j]`

## Requirements

- `c` may hold old data when you're called. Overwrite it.
- Any `n` works, including 0, 1, and sizes that aren't a multiple of a block size.
- `a` and `b` aren't changed.
- For `n = 512`, be at least 1.8 times as fast as the textbook version below. A good solution does much better.

```cpp
for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
        double sum = 0;
        for (std::size_t k = 0; k < n; ++k) sum += a[i * n + k] * b[k * n + j];
        c[i * n + j] = sum;
    }
```

## Constraints

- `c` doesn't overlap `a` or `b`.
- You may add up the products in any order. The tests use small whole numbers, for which every order gives the exact result.
- You don't need threads, intrinsics or a better algorithm such as Strassen's.

## Example

```cpp
double a[] = {1, 2,
              3, 4};
double b[] = {5, 6,
              7, 8};
double c[4];
multiply(a, b, c, 2);  // c is {19, 22,
                       //       43, 50}
```

## Why this matters

Your version does exactly as many multiplications and additions as the textbook one. All of the speed comes from the order in which you touch memory. The same thinking applies to covariance matrices, regressions, and any large table of market data that you can walk through in more than one direction. "Why is this loop slow, and how would you fix it?" is a natural interview question, and this is the classic example.
