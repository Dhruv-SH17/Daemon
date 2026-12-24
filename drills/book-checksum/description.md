## Task

Some exchanges, mostly for crypto, send a checksum of the top of the book with their updates. You compute the same checksum from your own copy. If the two differ, your book is wrong and you need a new snapshot. Write it.

```cpp
struct Level { std::int64_t price; std::uint64_t qty; };

std::uint32_t crc32(std::string_view data);
std::uint32_t book_checksum(std::span<const Level> bids, std::span<const Level> asks);
```

## Requirements

**`crc32`** is the common CRC-32, as used by zip files and Ethernet:

1. Start with `crc = 0xFFFFFFFF`.
2. For each byte, set `crc = crc ^ byte`. Then, 8 times: if the lowest bit of `crc` is 1, shift it right by one and XOR it with `0xEDB88320`. Otherwise, only shift it right by one.
3. The result is `crc ^ 0xFFFFFFFF`.

You may process a byte at a time with a table instead. The result is the same.

**`book_checksum`** is the CRC-32 of a piece of text built from the best 10 levels:

- Go through positions 0 to 9. For each, take the bid's price, the bid's quantity, the ask's price and the ask's quantity.
- If a side has no level at that position, leave its two numbers out.
- Write the numbers in decimal with `:` between them. There's no `:` at the end.
- An empty book gives the checksum of the empty string, which is 0.

Both sides are given best first, and may have more than 10 levels.

## Example

```cpp
crc32("123456789");  // 0xCBF43926
// bids 100 x 5, 99 x 3 and asks 101 x 7, 102 x 1
// text: "100:5:101:7:99:3:102:1"
book_checksum(bids, asks);  // 0x5FD07C58
```
