## Task

Each of these functions is right for ordinary inputs and has undefined behaviour, or a wrong answer, at the edges. Fix them so that they're correct for **every** input the comments allow.

```cpp
// price * quantity. Both can be any int32.
std::int64_t notional(std::int32_t price, std::int32_t quantity);

// The distance between a and b. Both can be any int32.
std::uint32_t distance(std::int32_t a, std::int32_t b);

// True if position + quantity > limit, for any int32 values.
bool exceeds(std::int32_t position, std::int32_t quantity, std::int32_t limit);

// A value whose lowest `bits` bits are 1 and the rest 0. `bits` is from 0 to 64.
std::uint64_t low_mask(int bits);

// Reads 4 bytes in the machine's own byte order, from any address.
std::uint32_t load_u32(const unsigned char* p);
```

## Requirements

- Keep the signatures.
- No undefined behaviour for any allowed input. The tests run with the sanitizers.

## Example

```cpp
notional(2'000'000'000, 3);                  // 6'000'000'000
distance(-2'147'483'648, 2'147'483'647);     // 4'294'967'295
exceeds(2'147'483'647, 1, 2'147'483'647);    // true
low_mask(64);                                // 0xFFFFFFFFFFFFFFFF
```
