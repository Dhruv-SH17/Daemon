The multiplications don't depend on each other, so the CPU overlaps them already. The additions do: each one needs the total from the one before. An addition takes 2 to 4 cycles on most cores, so the simple loop can't do better than that per element, however wide the core is.

Four totals give four chains that run side by side. Unrolling the loop alone changes nothing, because the chain is still there. That's the second wrong solution.

The compiler can't do this for you. Floating point addition isn't associative, so a different order can change the last bits of the result, and GCC only does that if you allow it with `-ffast-math` or `-fassociative-math`.

**Say it aloud:** "This loop is latency-bound on the addition. I'll keep several totals, so that several additions are in flight at once."
