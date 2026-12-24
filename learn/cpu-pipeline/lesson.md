A 4 GHz core ticks every 0.25 ns, and each tick is a **cycle**. An integer multiplication takes about 3 cycles, yet a good loop can finish four or more instructions in every cycle. Both are true because a core works on many instructions at once. Once you can see which of your instructions have to wait for each other, you can explain most surprising timings.

## The assembly line

Running an instruction takes several steps. The classic teaching example has five:

1. **Fetch** the instruction from the instruction cache.
2. **Decode** it, and read its registers.
3. **Execute** it.
4. Access **memory**, if it's a load or store.
5. **Write back** the result to a register.

A simple processor would finish one instruction before it starts the next. A **pipeline** works like an assembly line instead. While one instruction executes, the next is being decoded, and the one after that is being fetched.

```
cycle          1    2    3    4    5    6    7
instruction 1  IF   ID   EX   MEM  WB
instruction 2       IF   ID   EX   MEM  WB
instruction 3            IF   ID   EX   MEM  WB
```

Each instruction still takes 5 cycles, but one *finishes* every cycle. With `n` instructions and no delays, the total is `n + 4`.

## Two words to keep apart

- **Latency:** the cycles from the start of an operation until its result can be used.
- **Throughput:** how many of them can be started per cycle.

They're nearly independent. On many recent x86-64 cores, a floating point addition has a latency of 2 to 4 cycles, but two can start in every cycle. Rough figures:

| Operation | Latency (cycles) | Can start |
|---|---|---|
| Integer add, compare, logic | 1 | 4 or more per cycle |
| Integer multiply | 3 | 1 or 2 per cycle |
| Load from L1 | 4 to 5 | 2 or 3 per cycle |
| Floating point add or multiply | 2 to 4 | 2 per cycle |
| 64-bit integer divide | 10 to 20 | one every several cycles |

## Wider, and out of order

Modern cores go further in two ways.

They're **superscalar**: several pipelines side by side, so 4 to 8 instructions can start in one cycle. The number actually finished per cycle is called **IPC** (instructions per cycle). `perf stat` reports it. Below 1 usually means that the core is waiting for memory or recovering from wrong branch guesses. Above 3 is very good.

They're also **out of order**. The core reads instructions in program order into a large waiting area, called the **reorder buffer**, which holds several hundred. Each one runs as soon as its inputs are ready, even if an earlier one is still waiting. Results are then made official (**retired**) in the original order, so your program can't tell.

This is how the core hides small delays. While one load waits for L2, it works on later instructions that don't need that value. It can't hide a trip to main memory. A miss of 400 cycles fills the reorder buffer long before the data arrives, and then everything stops.

## The critical path

Out-of-order execution has one limit that no hardware can remove. If B needs A's result, B must wait for A. The longest chain of such dependencies is the **critical path**, and the code can't run faster than that.

```cpp
double sum = 0;
for (int i = 0; i < n; ++i) sum += p[i];
```

The loads are independent, so they overlap. But every addition needs the sum from the one before. With an addition latency of 3 cycles, this loop takes 3 cycles per element, and most of the core sits idle.

Now keep four sums:

```cpp
double s0 = 0, s1 = 0, s2 = 0, s3 = 0;
for (int i = 0; i + 4 <= n; i += 4) {
    s0 += p[i];     s1 += p[i + 1];
    s2 += p[i + 2]; s3 += p[i + 3];
}
double sum = s0 + s1 + s2 + s3;   // then add the last few elements
```

There are now four chains, and each is a quarter as long. On a Zen 5 laptop, this went from 0.60 to 0.15 ns per element, exactly four times faster, with no SIMD and the same number of additions.

How many chains do you need? Enough to fill the pipeline: **latency times throughput**. With a latency of 4 and 2 additions per cycle, that's 8.

The compiler won't do this for `double` by default, because changing the order of additions can change the rounding. For integers it can, and at `-O3` it often does.

So for any hot loop, ask: is it **latency-bound**, held up by a chain, or **throughput-bound**, with simply too many instructions? More chains fix the first. Only less work, or [SIMD](/learn/simd), fixes the second.

## Slow exceptions

A few operations break the usual figures. Division is slow and barely pipelined, so replace a repeated `x / d` with `x * inv`, if a tiny rounding difference is acceptable. **Subnormal** numbers, which are smaller than about 2.2e-308 for a `double`, can take over 100 cycles on some Intel processors. A decaying average that never quite reaches zero can drift into that range.

## Common mistakes

- **Adding up latencies** to estimate the time of a block of code. Independent instructions overlap, so only the critical path adds up.
- **Unrolling a loop without splitting the chain.** `sum += a; sum += b;` is still one chain.
- **Timing one instruction by itself.** The clock reading overlaps with the work around it. Time many repetitions, and decide whether you want latency (feed each result into the next) or throughput.

## In an interview

You might be asked why a loop is slower than the instruction count suggests. Look for the value that's carried from one iteration to the next.

Say: "The bottleneck is the dependency through `sum`. Each addition waits for the last, so it's bound by latency. I'd keep several partial sums, enough to cover latency times throughput, and combine them at the end. For floating point, that changes the rounding slightly, so I'd check that it's acceptable."
