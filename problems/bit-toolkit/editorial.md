## The small functions

- **`is_pow2`.** `x & (x - 1)` clears the lowest set bit. A power of two has only one, so the result is 0. The value 0 also gives 0, so it needs its own check.
- **`align_up`.** Adding `align - 1` carries `x` up to or past the next multiple, unless it's already on one. The mask then clears the low bits.
- **`next_pow2`.** `std::bit_width(x - 1)` is the number of bits needed for `x - 1`. Subtracting 1 first keeps exact powers of two unchanged. Above 2^63 the shift would be 64, which is undefined. x86 only uses the low 6 bits of a 64-bit shift count, so the hardware would shift by 0 and give 1.
- **`for_each_set_bit`.** Find the lowest set bit with `std::countr_zero`, then clear it with `bits &= bits - 1`. The loop runs once per set bit, not 64 times.

## The bitmap

Store 64 levels per word. For `find_next`, mask off the bits below `from` in the first word, then skip words that are 0, and use `countr_zero` on the first one that isn't. `find_prev` is the mirror image, with `countl_zero`.

The masks are where bugs hide. `~0 << (from % 64)`, on a 64-bit value, keeps bit `from` itself, and its shift is never more than 63. For `find_prev`, writing the mask as `(1 << (from % 64 + 1)) - 1` would shift by 64 when `from % 64` is 63.

A search costs O(N / 64) in the worst case, and `set`, `clear` and `test` are O(1).

## Adding a summary level

For a large range, add a second bitmap in which each bit says whether a word of the first is non-zero. One summary word then covers 4,096 levels, and a third layer brings that to 262,144, with only a few loads per search. `clear` must also clear the summary bit when a word becomes 0.

## Follow-up questions

- Which instruction does `countr_zero` compile to? `tzcnt` if the compiler may use BMI1. Otherwise it's based on `bsf`, with extra work for an input of 0. `std::countr_zero(0)` is defined and returns the width of the type, whereas `__builtin_ctzll(0)` is undefined.
- Why are power-of-two capacities so common? `index & (capacity - 1)` takes one cycle, while a 64-bit division takes many more. If the capacity is a compile-time constant, the compiler avoids the division anyway.
- How would you use this in an order book? Keep an array of levels indexed by price offset, plus a bitmap for each side. The best ask is the lowest set bit, and the best bid is the highest.
- What if prices drift out of the array's range? Move the window, which is slow but rare, or index it as a ring and keep far-away levels in a map.
