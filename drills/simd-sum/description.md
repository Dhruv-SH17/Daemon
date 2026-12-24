## Task

Add up an array of 32-bit integers with AVX2 intrinsics.

```cpp
std::int64_t sum(const std::int32_t* p, std::size_t n);
```

## Requirements

- The result is exact. The total can be much larger than 32 bits, but it always fits in 64.
- `p` can have any alignment that's valid for an `int32_t`, and `n` can be anything, including 0.
- Never read outside the array.
- With 4,096 elements, be at least 1.5 times as fast as a loop that adds one element at a time.

The code is compiled with `-mavx2`.

## Useful intrinsics

| Intrinsic | Does |
|---|---|
| `_mm_loadu_si128` | Loads 16 bytes from any address |
| `_mm256_cvtepi32_epi64` | Widens four signed 32-bit values to four 64-bit ones |
| `_mm256_add_epi64` | Adds four pairs of 64-bit values |
| `_mm256_storeu_si256` | Stores 32 bytes to any address |

## Example

```cpp
std::int32_t v[] = {1, -2, 3, 4, 5};
sum(v, 5);  // 11
```
