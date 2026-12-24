Every SIMD reduction has the same three parts: a main loop over whole vectors, a **horizontal** step that combines the lanes, and a scalar loop for the tail.

The trap is lane width. Adding with `_mm256_add_epi32` is twice as fast and wraps silently once a lane passes 2^31. Widening halves the number of lanes, but the answer is right. Note the difference between `cvtepi32` (signed) and `cvtepu32` (unsigned, which breaks negative values).

Two running totals keep two chains of additions going, as in scalar code.

**Say it aloud:** "Main loop, combine the lanes, then the tail. And I'll check that the lanes are wide enough for the total."
