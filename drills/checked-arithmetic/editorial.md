Signed overflow is undefined, so by the time you look at the result, it's too late. The compiler may assume `a + b` never overflowed, and delete a check such as `sum < a`. Move the terms around so that every step fits: `a > max - b`, when `b` is positive.

For multiplication, division gives the limit. Take care with signs, because dividing by a negative number flips the comparison. The trap is `min / -1`, which itself overflows. Choosing which operand to divide by avoids it: with mixed signs, divide `min` by the positive one.

In real code, use `__builtin_mul_overflow` with GCC or Clang. It compiles to the multiplication and a jump on the overflow flag. C++26 adds `ckd_mul`, in `<stdckdint.h>`.

**Say it aloud:** "I check before the operation, using arithmetic that can't overflow itself."
