# What these roles expect

Researched in December 2026, before the questions were written.

**How far to trust this.** Most sources are interview prep sites, and several say outright that their questions aren't verified employer questions. The first-hand reports I found were short and anonymous, and some pages (Glassdoor, 1point3acres) couldn't be opened. The topics below recur across independent sources, which makes them a sound guide to what to study. They aren't evidence of what any one firm will ask.

## Typical interview loop

One guide describes five to seven rounds: a timed coding screen, a C++ deep dive, concurrency, low-latency reasoning, an order book or matching engine, and code reading or debugging.

## Topics, and where they're covered

| Topic | What comes up | Coding questions |
|---|---|---|
| Ownership and RAII | Write `unique_ptr`, a file wrapper, `shared_ptr`; explain leaks and cycles | 1, 2, 31 |
| Object lifetime and the standard library | Write `vector` or `optional`; exception safety; small-buffer optimisation | 7, 9, 10, 27, 36 |
| Allocation on the hot path | Memory pools and custom allocators, and why `malloc` hurts tail latency | 12, 13 |
| Compile-time C++ | Virtual calls versus templates, concepts, removing adjacent duplicates from a value list | 8, 17, 28 |
| Memory model and lock-free code | SPSC queue, each memory order, compare-and-swap, ABA, x86 versus ARM | 14, 16, 32, 33, 34 |
| Blocking concurrency | Thread-safe queue, thread pool | 15, 35 |
| Caches and CPU | False sharing, fitting a struct to a cache line, AoS versus SoA, branches, SIMD | 3, 6, 23, 24, 40 |
| Market data and networking | Binary feed parsing, byte order, sequence gaps, redundant feeds, sockets | 4, 5, 20, 21, 37 |
| Order books and matching | Add, cancel, top of book, price-time priority | 29, 30 |
| Data structures and algorithms | LRU cache, hash map, sliding-window maximum, timers | 11, 18, 22, 39 |
| Numerics, mostly at banks | Monte Carlo and variance reduction, implied volatility, stable statistics | 19, 25, 26 |
| Low-latency tooling | Logging without blocking, measuring rather than guessing | 38 |

Job adverts also ask for Linux tuning, NUMA, profiling with `perf` or VTune, and sometimes kernel bypass (DPDK, Onload). Those are hard to judge as code, so the multiple choice questions cover them.

## Sources

- [C++ for quants: what HFT and low-latency firms test](https://www.techinterview.org/post/3233474597/cpp-quant-interviews/)
- [The lock-free queue question](https://www.techinterview.org/post/3233476386/lock-free-queue-hft-interview-question/)
- [The quant developer interview loop, round by round](https://www.techinterview.org/post/3233477393/quant-developer-interview-loop/)
- [Quantt: C++ quant interview questions](https://www.quantt.co.uk/resources/cpp-quant-interview-questions)
- [Quantt: quant developer interview questions](https://www.quantt.co.uk/resources/quant-developer-interview-questions)
- [eFinancialCareers: hard C++ questions for HFT](https://www.efinancialcareers.co.uk/news/c-plus-plus-interview-questions-hft-high-frequency-trading)
- [A review of getcracked.io](https://xhovanim8.github.io/posts/getcracked-io)
- [Low-latency C++ developer skill set](https://bharthu58.github.io/wiki/c-ull-developer-skillset/)

Read only as search summaries, not in full: [Monte Carlo methods for quant interviews](https://www.techinterview.org/post/3233474587/monte-carlo-methods-quant-interviews/), and job adverts on Dice, WeAreDevelopers and IT Jobs Watch.
