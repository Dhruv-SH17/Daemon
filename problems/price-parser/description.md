## Prerequisites

**What you should already know**

- How to loop over a `std::string_view` and turn a digit character into a number
- Why `0.1` can't be stored exactly in a `double`
- The range of `int64_t`

**What to study first**

- [Arithmetic overflow](https://en.cppreference.com/w/cpp/language/operator_arithmetic#Overflows): what is defined for unsigned types, and what isn't for signed ones
- [GCC's overflow built-ins](https://gcc.gnu.org/onlinedocs/gcc/Integer-Overflow-Builtins.html), such as `__builtin_mul_overflow`
- Fixed-point numbers: storing a price as a whole number of its smallest unit

## Task

Parse a decimal price such as `"101.25"` into a whole number of ticks. One tick is 10 to the power of `-decimals`, so with `decimals = 4` a tick is 0.0001 and the result is 1,012,500. Storing a price as a scaled integer like this is called fixed point.

```cpp
enum class ParseStatus { Ok, Invalid, TooPrecise, Overflow };

struct ParsedPrice {
    ParseStatus status;
    std::int64_t ticks;  // 0 unless status is Ok
};

constexpr ParsedPrice parse_price(std::string_view text, int decimals) noexcept;
```

## Accepted text

An optional `-`, then one or more digits, then optionally a `.` followed by one or more digits. Nothing else is allowed: no `+`, spaces, exponents or thousands separators. So `"5."`, `".5"`, `"-"` and `""` are all invalid. Leading zeros are fine, and `"-0"` is 0.

## Requirements

Return the first status that applies:

1. `Invalid` if the text doesn't match the format above.
2. `TooPrecise` if the price isn't a whole number of ticks. With `decimals = 2`, `"1.005"` is too precise, but `"1.2300"` is 123 because the extra digits are zeros.
3. `Overflow` if the number of ticks doesn't fit in `std::int64_t`. The full range is valid, including the lowest value.
4. `Ok` otherwise.

Also:

- Don't use floating point, and don't allocate memory.
- The text may not be null-terminated, so never read past its end.
- It must work in constant expressions.

## Constraints

- `decimals` is between 0 and 18.
- The text can be any length.

## Example

```cpp
parse_price("101.25", 4);  // Ok, 1012500
parse_price("-0.5", 2);    // Ok, -50
parse_price("1.005", 2);   // TooPrecise
parse_price("1e5", 2);     // Invalid
```

## Why this matters

FIX messages and most crypto exchange feeds send prices as text, so parsing them is part of the hot path. Binary floating point can't represent most decimal prices exactly. For example, `1.15 * 100` as a `double` is slightly less than 115, and truncating it gives 114, the wrong tick. Order books therefore usually hold integers.

A parser that guesses at bad input is dangerous here, because the guess can become an order. Interviewers look for clean handling of the edge cases, overflow above all.
