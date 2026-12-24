Lane 0 holds the lowest address, and its bit is the lowest bit of the mask. So `countr_zero` gives the first match directly.

`_mm256_movemask_epi8` works too, but it gives four bits per 32-bit lane, so the position must be divided by 4. `_mm256_movemask_ps` gives one bit per lane. The cast to a float vector only changes the type, and costs nothing.

AVX2 has only `cmpgt` and `cmpeq` for integers, and `cmpgt` is **signed**. For "less than", swap the arguments. For unsigned values, flip the top bit of both sides first.

Compilers used to give up on any loop that can exit early. GCC 15 does turn the simple version of this one into SIMD, but only at `-O3`, not at `-O2`. More complicated searches still need intrinsics.
