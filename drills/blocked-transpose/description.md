## Task

Write the transpose of a matrix into another matrix.

```cpp
void transpose(const double* in, std::size_t rows, std::size_t cols, double* out);
```

`in` has `rows` rows and `cols` columns. `out` has `cols` rows and `rows` columns. Both are stored row by row, so set `out[c * rows + r]` to `in[r * cols + c]` for every `r` and `c`.

## Requirements

- Any shape works, including empty, non-square, and sizes that aren't a multiple of your tile size.
- `in` and `out` don't overlap.
- For a 2048 x 2048 matrix, be at least 1.5 times as fast as the simple double loop.

## Example

```cpp
double in[] = {1, 2, 3,
               4, 5, 6};
double out[6];
transpose(in, 2, 3, out);  // out is {1, 4,
                           //         2, 5,
                           //         3, 6}
```
