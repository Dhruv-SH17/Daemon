A core has registers that hold eight `int`s at once, and instructions that work on all eight in the time of one. This is **SIMD**: single instruction, multiple data. It's behind fast parsers, pricing libraries and column databases. In an interview, you should know what stops the compiler from using it, and be able to write a simple loop by hand.

## Registers and lanes

A SIMD register is split into **lanes**, one for each value.

| Instruction set | Width | `float` or `int` lanes | `double` lanes |
|---|---|---|---|
| SSE2 (every x86-64 CPU) | 128 bits | 4 | 2 |
| AVX2 (nearly all since 2015) | 256 bits | 8 | 4 |
| AVX-512 (many servers) | 512 bits | 16 | 8 |
| NEON (64-bit ARM) | 128 bits | 4 | 2 |

An addition works lane by lane:

```
   a:   1   2   3   4   5   6   7   8
   b:  10  10  10  10  10  10  10  10
a + b: 11  12  13  14  15  16  17  18     one instruction
```

It works best when the same operation applies to many values that sit **next to each other** in memory. That's why a struct of arrays suits SIMD, and an array of structs doesn't.

## Let the compiler try first

GCC turns simple loops into SIMD by itself. This is **auto-vectorisation**. It's on at `-O3`, and at `-O2` in simple cases. By default GCC may only use SSE2, so tell it which CPU you have, with `-march=x86-64-v3` (AVX2) or `-march=native`.

These stop it:

- **Floating point sums.** Reordering the additions could change the rounding. `-ffast-math` permits it.
- **Possible overlap.** If `out` might point into `in`, the order of reads and writes matters. The compiler may add a check at run time, or give up.
- **A dependency** from one iteration to the next.
- **Leaving the loop early**, as in a search. Recent versions of GCC manage simple cases, but only at `-O3`.
- **Function calls** that can't be inlined.

Use `-fopt-info-vec-missed` to ask GCC why. When the compiler can't, or you need to be sure, use intrinsics.

## Intrinsics

An **intrinsic** is a function that compiles to one instruction. Include `<immintrin.h>`, and compile with `-mavx2`. The names follow a pattern:

```
_mm256_add_epi32
   |    |    |
   |    |    +-- lane type: epi8, epi32, epi64 (integers), ps (float), pd (double)
   |    +------- operation
   +------------ width: _mm is 128 bits, _mm256 is 256
```

The register types are `__m256i` (integers), `__m256` (`float`) and `__m256d` (`double`).

Every loop has the same shape: set up, whole vectors, combine, and finish the **tail**.

```cpp
float sum(const float* p, std::size_t n) {
    __m256 total = _mm256_setzero_ps();
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8)
        total = _mm256_add_ps(total, _mm256_loadu_ps(p + i));

    float lanes[8];
    _mm256_storeu_ps(lanes, total);          // combine the lanes
    float s = 0;
    for (float x : lanes) s += x;

    for (; i < n; ++i) s += p[i];            // the last 0 to 7 values
    return s;
}
```

The condition is `i + 8 <= n`, not `i < n`. Otherwise the last load reads past the end of the array.

## There's no `if`

All the lanes run the same instruction, so you can't branch on one of them. Instead, a comparison gives a **mask**: all ones in the lanes where it's true, and all zeros where it's false.

To add up only the quantities whose price is above a limit, clear the others:

```cpp
__m256i keep = _mm256_cmpgt_epi32(price, limit);        // -1 or 0 in each lane
total = _mm256_add_epi32(total, _mm256_and_si256(qty, keep));
```

`_mm256_blendv_epi8(a, b, mask)` picks between two results. This is [branchless code](/learn/branch-prediction), eight lanes at a time.

## Compare, movemask, count

For searching and parsing, you want an answer in an ordinary integer. **Movemask** takes the top bit of every lane and packs them into an `int`:

```cpp
__m256i eq = _mm256_cmpeq_epi8(block, _mm256_set1_epi8('|'));   // 0xFF where equal
unsigned mask = _mm256_movemask_epi8(eq);                       // one bit per byte
```

Then use bit tricks. `mask != 0` means that something matched. `std::popcount(mask)` counts the matches. `std::countr_zero(mask)` is the position of the first one, because lane 0 is the lowest bit. `mask &= mask - 1` removes it, so that you can move on to the next. Learn this pattern, as it solves most SIMD questions.

## How much faster?

At most the number of lanes, and usually less. Data in main memory is limited by bandwidth, and SIMD doesn't change that. **Amdahl's law** limits the rest: if a fraction `f` of the time gets `s` times faster, the whole becomes `1 / ((1 - f) + f / s)` times faster.

On older Intel servers, heavy AVX-512 code also lowered the clock speed, which slowed down everything else on that core. Recent processors suffer much less.

## Common mistakes

- **Forgetting the tail**, or reading past the end to avoid it.
- **Overflowing narrow lanes.** Eight 32-bit totals overflow just as one does. Widen to 64 bits first.
- **Using `_mm256_load_si256` on unaligned data.** It needs a 32-byte boundary and can crash without one. Use `loadu`, which is just as fast when the data happens to be aligned.
- **Mixing up `movemask_epi8` and `movemask_ps`.** The first gives a bit for each byte, so a 32-bit lane has four of them.
- **Running AVX2 code on a CPU that lacks it.** It stops with an illegal instruction. Check with `__builtin_cpu_supports("avx2")`.

## In an interview

Write the scalar loop first, and say what blocks the compiler. Then say your plan before you type: "I'll load 32 bytes, compare them all, and use movemask to get a bit for each match. `countr_zero` gives the first position. The last partial block goes through the scalar loop." Nobody expects you to remember every intrinsic's name. They do expect the tail, the lane width and the mask to be right.
