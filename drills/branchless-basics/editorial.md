Everything here is a comparison turned into a mask. `-static_cast<int>(condition)` is all ones or all zeros, and `&` with a mask keeps a value or clears it.

Two versions that you'll find online are wrong at the extremes. `b + ((a - b) & ((a - b) >> 31))` overflows when `a - b` doesn't fit, and `(x ^ m) - m` on a signed `int` overflows for the lowest value. Signed overflow is undefined behaviour, so do the arithmetic on unsigned values, or compare instead of subtracting.

In real code, write `std::min` or `?:` first. The compiler usually turns them into a conditional move or a SIMD minimum. Use masks when you've seen a branch in the assembly, and measured that it's often mispredicted.
