## Approach

Make one pass and add each digit to a single integer, whether it comes before or after the point. Count the digits after the point, up to `decimals`. At the end, multiply by 10 for each missing decimal.

This avoids a common bug. If you parse the two halves separately, `"1.05"` gives 1 and 5, and it's easy to rebuild that as 1.5.

## Edge cases

- **Status order.** An error found early can't be returned at once, because a later character may make the text invalid. Record overflow and extra precision in flags, and decide at the end.
- **The lowest value.** -9,223,372,036,854,775,808 fits, but its positive counterpart doesn't. Accumulating downwards from 0 covers both signs, and the only extra check is when negating for a positive price.
- **Overflow.** Signed overflow is undefined behaviour, so you can't detect it afterwards by checking whether the sign changed: the compiler may assume that it never happens. `__builtin_mul_overflow` reports whether it overflowed, and always stores the wrapped result. The portable version compares with `min / 10` before multiplying.
- **Long zeros.** `"0000...1"` and `"1.5000...0"` are valid at any length, so a limit on the number of characters would be wrong.

It takes O(n) time and O(1) space.

## Going faster

The loop is slow for two reasons. Each multiplication waits for the last one, and the branches depend on the text, so some are mispredicted. If the format is known, such as 8 digits at a fixed position, you can load 8 bytes into a `uint64_t` and convert all of them with three multiplications. This technique is called SWAR (SIMD within a register). It's only worth it when you control the format, or can check it cheaply.

## Follow-up questions

- Why not parse a `double`, multiply and round? It works for small prices if you round correctly, but a `double` has 53 bits of precision, so large values lose ticks. `strtod` also accepts `"1e5"` and `"nan"`.
- What if the tick is 0.25, as in some futures? Parse to a decimal scale first, then check that the result is divisible by the tick size in that scale.
- Why return a status instead of throwing? Bad input from a network is expected, and throwing an exception is slow, often a microsecond or more. With C++23 you could return `std::expected`.
- How would you print the ticks back? Work on the unsigned magnitude, so that the lowest value is safe, and keep the leading zeros of the fraction.
