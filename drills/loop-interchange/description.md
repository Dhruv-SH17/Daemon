## Task

Total each column of a matrix.

```cpp
void column_sums(const std::int32_t* m, std::size_t rows, std::size_t cols, std::int64_t* out);
```

The matrix is stored row by row, so element (r, c) is `m[r * cols + c]`. Write the total of column `c` to `out[c]`.

## Requirements

- `out` has room for `cols` values and may hold old data. Overwrite it.
- Totals can be larger than 32 bits.
- `rows` or `cols` can be 0. With no rows, every total is 0.
- On a 3000 x 3000 matrix, be at least twice as fast as a version that finishes one column before it starts the next.

## Example

```cpp
std::int32_t m[] = {1, 2, 3,
                    4, 5, 6};
std::int64_t out[3];
column_sums(m, 2, 3, out);  // out is {5, 7, 9}
```
