## Prerequisites

**What you should already know**

- Binary numbers, and the operators `&`, `|`, `~`, `<<` and `>>`
- Unsigned integers, and how they wrap around

**What to study first**

- [The `<bit>` header](https://en.cppreference.com/w/cpp/header/bit), especially [`std::countr_zero`](https://en.cppreference.com/w/cpp/numeric/countr_zero)
- [Shift operators](https://en.cppreference.com/w/cpp/language/operator_arithmetic#Bitwise_shift_operators), and which shift amounts are undefined
- [Bit arrays](https://en.wikipedia.org/wiki/Bit_array): storing many yes-or-no values in 64-bit words

## Task

Write four small bit functions, then a bitmap that records which price levels of an order book hold orders.

```cpp
constexpr bool is_pow2(std::uint64_t x) noexcept;
constexpr std::uint64_t align_up(std::uint64_t x, std::uint64_t align) noexcept;
constexpr std::uint64_t next_pow2(std::uint64_t x) noexcept;

template <class F>
constexpr void for_each_set_bit(std::uint64_t bits, F&& f);

template <std::size_t N>
class LevelBitmap {
public:
    constexpr void set(std::size_t level) noexcept;
    constexpr void clear(std::size_t level) noexcept;
    constexpr bool test(std::size_t level) const noexcept;
    constexpr std::size_t find_next(std::size_t from) const noexcept;
    constexpr std::size_t find_prev(std::size_t from) const noexcept;
};
```

## Requirements

- `is_pow2(x)` says whether `x` is a power of two. 0 is not.
- `align_up(x, align)` returns the smallest multiple of `align` that is at least `x`. `align` is a power of two, and the result fits in 64 bits.
- `next_pow2(x)` returns the smallest power of two that is at least `x`. `next_pow2(0)` is 1. If the answer doesn't fit in 64 bits, it returns 0.
- `for_each_set_bit(bits, f)` calls `f` with the position of each set bit, lowest first. Position 0 is the least significant bit. The position may be any integer type.
- A new `LevelBitmap` is empty. Setting a level twice, or clearing an empty one, is fine.
- `find_next(from)` returns the lowest set level that is at least `from`, or `N` if there is none. It returns `N` if `from >= N`.
- `find_prev(from)` returns the highest set level that is at most `from`, or `N` if there is none. If `from >= N`, it searches from the top level.
- Everything must work in constant expressions.
- The searches should check 64 levels at a time. On a sparse bitmap of 65,536 levels, `find_next` must be at least 4 times faster than a loop that checks one level at a time.

`std::has_single_bit`, `std::bit_ceil`, `std::bit_floor` and `std::bitset` are not allowed. The rest of `<bit>` is, including `std::countr_zero`, which counts the zeros below the lowest set bit.

## Constraints

- `N` is at least 1, and need not be a multiple of 64.
- Levels passed to `set`, `clear` and `test` are below `N`.

## Example

```cpp
align_up(13, 8);  // 16
next_pow2(100);   // 128

LevelBitmap<200> asks;
asks.set(70);
asks.set(150);
asks.find_next(71);   // 150
asks.find_prev(71);   // 70
asks.find_next(151);  // 200: none
```

## Why this matters

These functions are common in low-latency code. Ring buffers round their capacity up to a power of two so that they can mask instead of divide, and allocators round addresses up.

The bitmap solves a real order book problem. When the best level empties, you need the next one that has orders, and most levels may be empty. A single comparison with 0 rules out 64 of them. Bit manipulation also comes up directly in interviews, often with "now do it without a loop".
