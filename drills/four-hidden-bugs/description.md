## Task

Each function in the starter code has undefined behaviour for some input the comment allows. Fix all four.

```cpp
// Index of the last x in v, or -1 if there isn't one. v may be empty.
long last_index_of(const std::vector<int>& v, int x);

// A view of the longest name (the first, if several tie), or an empty view if there are none.
// The view must stay valid for as long as `names` does.
std::string_view longest_name(const std::vector<std::string>& names);

// h = h * 31 + byte for each byte, starting from 7, keeping the low 32 bits.
std::uint32_t checksum(std::string_view text);

// Rotates x left by n bits. n is from 0 to 31.
std::uint32_t rotate_left(std::uint32_t x, unsigned n);
```

## Requirements

- Keep the signatures.
- Bytes count as 0 to 255 in `checksum`.
- Write `rotate_left` with shifts, not `std::rotl`.

## Example

```cpp
last_index_of({5, 6, 5}, 5);              // 2
longest_name({"bid", "offer"});           // "offer"
checksum("ab");                           // (7 * 31 + 97) * 31 + 98 == 9832
rotate_left(0x80000001, 1);               // 3
```
