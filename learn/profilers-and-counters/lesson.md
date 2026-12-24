Programmers are bad at guessing where time goes. A profiler tells you **where** the program is slow. Hardware counters tell you **why**. You need both before you change anything.

This lesson assumes that you know what a cache miss and a branch misprediction are. If not, read [The memory hierarchy](/learn/memory-hierarchy) and [Branch prediction](/learn/branch-prediction) first.

## Two kinds of profiler

A **sampling** profiler interrupts the program many times a second and notes what it was doing. If 30% of samples are in `parse`, then `parse` takes about 30% of the time. The cost is low and spread evenly, so you can use it on real programs. It can't see rare events: a stall that happens once a minute gets lost.

An **instrumenting** profiler, or a **tracer**, records an event every time something happens, such as entering a function. It sees every call and its exact length, but it adds cost to each one. A 5 ns function can end up looking ten times slower than it is.

Use sampling for "what uses the CPU?" and tracing for "what happened during that one slow request?".

## Using perf

`perf` is the standard Linux profiler. Four commands cover most needs:

```
perf stat ./app              # totals: cycles, instructions, misses
perf record -g ./app         # sample call stacks into perf.data
perf report                  # browse the samples by function
perf annotate                # see which instructions the samples hit
```

Build with `-O2 -g`. Debug information doesn't change the generated code, and without it you only see addresses.

Stacks need extra care. By default, `-g` walks the chain of **frame pointers**, and GCC leaves those out when optimising. The stacks then look broken. Add `-fno-omit-frame-pointer`, or use `--call-graph dwarf`, which is slower and produces large files.

## Self time and total time

For each function there are two figures:

- **Self**: samples where this function itself was running.
- **Total** (perf calls it "children"): samples where it was anywhere on the stack.

`main` has a total near 100% and a self time near 0. High self time shows where the work is done. High total and low self time shows which caller is responsible for it.

## Flame graphs

A flame graph draws every sampled stack at once.

```
               |      copy      |
|  log | parse |      send      |
|             main              |
```

- **Width** is the share of samples, so wide means expensive.
- **Height** is only call depth. A tall tower isn't a problem.
- **Left to right is alphabetical**, not time. That's what lets equal stacks merge into one box.

Look for wide boxes with nothing on top. In the picture, `copy` is the widest of these.

An ordinary CPU profile only shows time **on** the CPU. If a request takes 10 ms and 9 of those are spent waiting for a lock or a disk, the flame graph shows the other 1. For waiting time, you need an off-CPU profile, which records when threads are switched out and why, or a tracer such as `strace` or `bpftrace`.

## Hardware counters

Every core has a few registers that count events: cycles, instructions, cache misses, branch misses. `perf stat` reads them.

Start with **IPC**, instructions per cycle. A current core can complete four or more instructions in a cycle.

| What you see | Likely story |
|---|---|
| IPC of 3 or more | The core is busy. Do less work, or use SIMD |
| IPC below 1, many cache misses | Waiting for memory. Fix the data layout |
| IPC below 1, many branch misses | Wasted work. Make branches predictable, or remove them |
| IPC below 1, neither | Look at divisions, long dependency chains, page faults and TLB misses |

IPC alone doesn't mean "fast". A loop that does useless work can have a very high one. Time is what counts, and IPC helps to explain it.

There are only a handful of counters. If you ask for more events than there are, perf takes turns and scales up the results, which is less accurate. The output shows a percentage beside each figure when that happens. Virtual machines often hide the counters completely.

## Top-down analysis

Raw miss counts can mislead: an out-of-order core hides many misses by doing other work. **Top-down analysis** asks a better question. Each cycle, the core has a fixed number of slots in which it could start an operation. What happened to each slot?

| Category | Meaning | Typical cause |
|---|---|---|
| Retiring | Did useful work | This is the good one |
| Bad speculation | Thrown away | Branch mispredictions |
| Front-end bound | No instructions ready | Instruction cache misses, huge code |
| Back-end bound | Instructions ready, but stuck | Data cache misses, or busy execution units |

Take the largest bad category and drill into it. On recent Intel cores, `perf stat -M TopdownL1` gives the first level. AMD cores from Zen 4 have similar metrics. The names vary, and `perf list` shows what your machine has.

## A worked example

A book builder takes 400 ns per message, and the target is 200.

1. `perf record -g` shows 55% of samples in `find_order`, nearly all of it self time.
2. `perf stat` shows an IPC of 0.4. Top-down says 70% back-end bound, mostly memory.
3. `perf annotate` puts the samples on a load through a list node pointer.
4. So the hash map is chasing pointers. Replace it with a flat, open-addressing map, and measure again.

Each step narrowed the question. **Amdahl's law** sets the limit: if a part takes a fraction `f` of the time and becomes `s` times faster, the whole becomes `1 / ((1 - f) + f / s)` times faster. Making `find_order` infinitely fast gives at most `1 / 0.45`, or 2.2 times.

## Common mistakes

- **Profiling a debug build.** The profile describes a different program.
- **Optimising a function with 2% of the time.** The most you can gain is 2%.
- **Trusting the exact instruction.** The interrupt arrives late, so samples often land one or more instructions after the slow one. Precise events (`cycles:pp`) reduce this.
- **Looking for tail latency in a CPU profile.** The slowest 0.1% barely shows. Record a trace, and look at slow requests on their own.

## In an interview

A common question is "this got slower after a release, what do you do?". Give a method, not a guess: confirm it with a measurement, compare profiles from before and after, find the function, use counters to find the cause, change one thing, and measure again. A good sentence is: "The flame graph tells me where, the counters tell me why, and Amdahl's law tells me whether it's worth fixing."
