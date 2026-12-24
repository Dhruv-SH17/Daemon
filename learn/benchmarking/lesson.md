Low-latency work is a loop: measure, change one thing, measure again. If the measurement is wrong, everything after it is guesswork. Most wrong answers come from a handful of mistakes, and interviewers like to ask about them.

## Timing a piece of code

Start with the simplest version:

```cpp
auto t0 = std::chrono::steady_clock::now();
int result = work();
auto t1 = std::chrono::steady_clock::now();
```

Use `steady_clock`. `system_clock` is the wall clock, and time synchronisation can move it backwards.

Reading the clock isn't free. On Linux it takes roughly 20 to 40 ns, because the kernel shares the time with your process through a page of memory (the vDSO) and no system call is needed. That's too slow and too coarse to time one 5 ns function. You have two choices:

- **Time a batch.** Run it a million times and divide. This gives a good average, but hides the slow calls.
- **Read the CPU's own counter.** `rdtsc` returns a time stamp counter that ticks at a constant rate on modern x86-64. The CPU can run instructions out of order, so careful code adds `lfence`, or uses `rdtscp`, to stop work from leaking out of the timed region.

## Making sure the work happens

Compilers remove code whose result is never used. A benchmark that reports 0.1 ns a call has usually measured an empty loop.

Two tools prevent it. Benchmark libraries call them `DoNotOptimize` and `ClobberMemory`:

```cpp
template <class T>
void do_not_optimize(const T& v) { asm volatile("" : : "r,m"(v) : "memory"); }
```

This emits no instructions. It tells the compiler that `v` is used and that memory may have changed. **Inputs need it too**: if the arguments are constants, the compiler may work out the answer in advance.

## Making the test like the real thing

A tight loop is the kindest possible setting. The code and data are in L1, and the branch predictor has learned the pattern. A real order path may run once a second, after other code has pushed it out of the caches. It can be ten times slower or worse. So:

- **Use realistic data.** Random or recorded inputs, not the same value each time. Predictable input trains the branch predictor.
- **Use a realistic size.** A 1,000-entry table fits in L1. The real one may not.
- **Measure cold as well as warm.** Decide which one your question is about.
- **Quieten the machine.** Pin the thread to a core, fix the CPU frequency, and stop other work.
- **Repeat, and compare fairly.** Alternate A and B rather than running all of A first. For small deterministic code, the fastest run is the least noisy figure. For a system, you need the whole distribution.

## Percentiles, not averages

Latency isn't a bell curve. Most requests are fast, and a few are very slow. Suppose that 99 requests take 10 µs and one takes 10 ms. The mean is about 110 µs, which describes none of them.

The **99th percentile**, or p99, is the value that 99% of requests are at or below. Report the median, p99, p99.9 and the maximum. The tail matters more than its size suggests:

- If one page needs 10 calls, the chance that at least one is slower than p99 is `1 - 0.99^10`, almost 10%.
- In trading, the slow moments are often the busy ones, when a price has just moved and speed matters most.

**You can't average percentiles.** The mean of two servers' p99s isn't the p99 of the two together. Keep the counts and merge those. That's why monitoring uses histograms, with buckets that get wider as values grow, so the relative error stays the same.

A percentile also needs enough samples. With 1,000 samples, p99.9 rests on the single slowest one or two.

## Coordinated omission

Say your load test sends a request every 10 ms and waits for each reply. The server stalls for one second. The test records **one** slow request, then carries on. In real life, about 100 requests would have arrived during that second and all of them would have waited.

The test slowed down exactly when the server did, so it left out the evidence. This is **coordinated omission**. To avoid it, fix the schedule in advance and measure each request from when it was **due**, not from when you managed to send it.

A related trap is where the clock starts. If you take the first timestamp after `recv` returns, you don't see time spent waiting in the socket buffer. Hardware timestamps, taken at the network card, do.

## Throughput and latency

**Throughput** is work per second, and **latency** is time per item. They aren't opposites, but they do trade. Batching improves throughput and makes the first item wait. **Little's law** links them:

```
items in the system = arrival rate * average time in the system
```

At 200,000 messages a second and 50 µs each, there are 10 messages in the system on average. As a server gets close to 100% busy, queues grow without limit, so latency climbs steeply well before throughput peaks.

## Common mistakes

- **Timing a debug build.** Always measure with the flags you ship.
- **Reporting a single run.** Noise of several percent is normal, so a 2% gain needs evidence.
- **Reporting only the mean.** It hides the tail and is distorted by it.
- **Printing or allocating inside the timed region.**
- **Optimising what the benchmark shows, not what the program needs.** Profile the real program first.

## In an interview

You'll be asked "how would you measure that?" about almost any claim of speed. Name the clock, how you keep the compiler honest, what input you'd use, and which percentiles you'd report. A good sentence is: "I'd replay recorded market data at the original times, timestamp at the network card, and compare p50, p99 and p99.9 before and after." Then say what would make you doubt your own result.
