## Task

Count how many times a byte appears in a buffer, using AVX2.

```cpp
std::size_t count_byte(const char* p, std::size_t n, char c);
```

## Requirements

- `p` can have any alignment, and `n` can be anything, including 0. `c` can be any byte.
- Never read outside the buffer.
- With 8,192 bytes, be at least 3 times as fast as a loop that checks one byte at a time.

The code is compiled with `-mavx2`.

## Useful intrinsics

| Intrinsic | Does |
|---|---|
| `_mm256_set1_epi8` | Copies one byte into all 32 lanes |
| `_mm256_loadu_si256` | Loads 32 bytes from any address |
| `_mm256_cmpeq_epi8` | For each byte, gives `0xFF` if equal and 0 if not |
| `_mm256_movemask_epi8` | Collects the top bit of each byte into a 32-bit integer |

## Example

```cpp
count_byte("35=D|55=VOD|", 12, '|');  // 2
```
