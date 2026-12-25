**Read the counters first.** At 3.8 instructions per cycle, the core is busy, not waiting. There are almost no cache misses. So a better data layout can't help much: the code is simply doing too much work. 3,000 instructions is a lot for one addition and one comparison.

**Then ask what the work is for.**

1. `describe` formats a debug line for every fill, and `write` throws it away if the log is off. An argument is worked out before the call, so the check inside `write` comes too late. Test `log_.enabled()` first.
2. `limits()` returns the vector **by value**. Each fill copies 2,000 limits, 16 KB, to read one of them. Return a `const` reference, and take it with `const auto&`. Plain `auto` would still make a copy.

**What about the map?** Its cost is inside `on_fill`'s own 6%. By Amdahl's law, making it free would gain about 6%. The note in the code was a guess.

| Version | Cycles for each fill | Speed-up |
|---|---|---|
| Before | about 800 | |
| Without the wasted formatting | about 550 | 1.5 times |
| Without the copy | about 470 | 1.7 times |
| Without either | about 95 | 8 times |

These are from one laptop, a Zen 5. Each fix on its own looks disappointing, because the other half is still there.

**Profile again afterwards.** Nearly 90% of the time is now `on_fill` itself, which includes the map. That's when replacing it becomes worth measuring. The order matters: the same change was pointless before.

**Say it aloud:** "The core was busy rather than stalled, so I looked for work that nobody needed. Half was formatting a line that got thrown away, and half was copying a vector to read one element."
