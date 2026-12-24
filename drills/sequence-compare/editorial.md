Subtract first, then look at the sign. `a - b` in unsigned arithmetic is the distance from `b` to `a` going forwards round the circle. Reading it as signed turns "nearly the whole way round" into "a little way back".

`in_window` uses the same subtraction without the sign. It's one comparison, and handles `seq < start` for free. The version with two comparisons breaks as soon as `start + size` wraps.

Comparing "within half the range" only works if the numbers really are close. TCP limits its window to 1 GiB, partly for this reason. On fast links an old duplicate could still land in the window after a full wrap, so TCP also compares timestamps. This is known as PAWS, protection against wrapped sequence numbers.

`unwrap` is worth remembering. Convert to 64 bits at the edge of your program, and nothing inside has to think about wrapping again.

**Say it aloud:** "I cast the wrapped difference to signed. It's correct while the two numbers are less than half the range apart."
