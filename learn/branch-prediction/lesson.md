Sorting an array can make a later loop over it ten times faster, even though the loop does exactly the same work. The reason is branch prediction. It's a favourite interview topic, because it separates people who count operations from people who know what the CPU does with them.

[Pipeline hazards](/learn/pipeline-hazards) explained why the core has to guess at all. Here is how it guesses, and what you can do when it can't.

## What a wrong guess costs

When the core meets a conditional branch, it predicts the direction and carries on at once. This is **speculative execution**. If the guess was right, the branch was almost free. If it was wrong, the core throws away everything that it started since, and begins again on the other path. That's a **misprediction**, and it costs about **15 to 20 cycles**, or 4 to 5 ns.

In that time, the core could have done 50 or more simple operations. So one branch that's wrong half of the time can cost more than the rest of the loop:

```cpp
for (int q : quantities)        // random values from 0 to 255
    if (q >= 128) total += q;
```

On a Zen 5 laptop, with the compiler stopped from removing the branch:

| Data | Time per element |
|---|---|
| Random | 2.8 ns |
| The same data, sorted | 0.2 ns |
| Random, branchless code | 0.3 ns |

## How the guess is made

The simplest useful predictor keeps a **two-bit counter** for each branch. It holds 0 to 3, goes up when the branch is taken, and down when it isn't. It predicts "taken" at 2 or 3.

```
     not taken ->                              <- taken
  0 strongly no     1 weakly no     2 weakly yes     3 strongly yes
```

Two bits, not one, so that a single surprise doesn't change its mind. A loop that runs 10 times is taken 9 times and then not taken once. The counter drops from 3 to 2 at the exit and still predicts "taken" next time. That's one mistake for each run of the loop. A one-bit predictor would make two.

But a counter can't learn a **pattern**, such as yes, no, yes, no. For that, the predictor also uses the **history** of recent branches. It combines the last few outcomes with the branch's address to choose a counter, so "after yes" and "after no" have separate counters. A scheme called **gshare** does this with one XOR, and you'll write it in a drill. Modern predictors use much longer histories, and get well over 95% of branches right in ordinary programs.

What nobody can predict is **new random information**. If a branch depends on whether the next price is above the last one, history doesn't help.

There's a separate predictor for the **target** of indirect jumps: virtual calls, function pointers and large `switch` statements. A virtual call that always goes to the same function is cheap. One that jumps between 8 types at random mispredicts most of the time.

## Does this branch matter?

| Branch | Predictable? | Leave it alone? |
|---|---|---|
| Loop condition | Yes, except for the exit | Yes |
| Error check that never fires | Yes | Yes |
| `if (side == Buy)` on a mixed feed | No | Consider removing it |
| Comparing keys in a binary search | No, by design | Consider removing it |

Measure with `perf stat -e branches,branch-misses`. A miss rate above a few per cent in a hot loop deserves a look.

## Removing the branch

**Branchless** code computes both outcomes, or a mask, and picks one with arithmetic. The core has nothing to guess.

A comparison is a value, 0 or 1:

```cpp
count += price > limit;             // instead of: if (price > limit) ++count;
```

Negate that to get a mask of all ones or all zeros:

```cpp
total += q & -static_cast<int>(q >= 128);   // adds q or 0
```

To filter a list, always write, and only move forward if you want to keep the value:

```cpp
out[kept] = x;
kept += x < limit;
```

And x86-64 has an instruction for choosing between two values, the **conditional move** (`cmov`). The compiler often uses it for `std::min`, `std::max` and simple `?:` expressions.

This turns a **control dependency** into a **data dependency**. That's the trade. The core can no longer run ahead: it must wait for the comparison, and for both values.

## When a branch is better

If the branch is predictable, keep it. A predicted branch costs almost nothing, and lets the core skip the work on the other side. A `cmov` always waits for both inputs. So don't replace a branch that guards an expensive or rarely needed calculation.

As a rough guide, branchless code costs a few extra cycles every time, and a branch costs about 20 cycles times its miss rate. With a 1% miss rate, that's 0.2 cycles, so the branch wins. With 50%, it's 10 cycles, so it loses.

## Hints to the compiler

`[[likely]]` and `[[unlikely]]` (C++20) tell the compiler which side to expect. They change the **layout** of the code: the likely side goes straight on, and the other is moved out of the way, which helps the instruction cache. They don't tell the CPU's predictor anything on current x86-64. Profile-guided optimisation (`-fprofile-use`) does the same from real measurements.

## Common mistakes

- **Assuming that `?:` is branchless.** It may compile to a jump, and an `if` may compile to a `cmov`. Look at the assembly, then measure.
- **Using `&&` in "branchless" code.** It must skip the right side when the left is false, which may need a jump. Use `&` on two `bool` values that are safe to evaluate.
- **Benchmarking with a short, repeated input.** The predictor learns it. Use a large amount of realistic data.
- **Finding the sign with `(a - b) >> 31`.** The subtraction can overflow, which is undefined behaviour. Compare instead.

## In an interview

If you're asked why the sorted array is faster, say: "The branch depends on the data. When it's sorted, the outcome is the same for long runs, so it's nearly always predicted. When it's random, half of the guesses are wrong, and each costs a pipeline flush of 15 to 20 cycles."

Then offer the fix, and its cost: "I'd make it branchless with a mask or a conditional move. That has a fixed cost, so I'd only do it if the miss rate is high."
