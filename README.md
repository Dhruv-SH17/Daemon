<p align="center"><img src="public/icon.svg" width="112" alt="Daemon logo"></p>
<h1 align="center">Daemon</h1>
<p align="center">Practice for C++ systems and quant developer interviews, with a judge that runs on your own computer.</p>

![A coding problem in Daemon, with the description on the left and the editor on the right](docs/images/problem.png)

Daemon is a local website with two sections:

- **40 coding problems**, from smart pointers to lock-free queues and a matching engine. Each has starter code, clear requirements, hints, related practice links, and an editorial with a full solution. The judge checks for wrong answers, memory errors, leaks, undefined behaviour, data races and slow code.
- **100 multiple choice questions** on C++, concurrency, CPUs, Linux, networking and trading. Every option has an explanation, and the ones you get wrong go on a list to retry.

Your code, submissions and answers are saved on your computer. After installation, it works offline. It's built for one person, not for hosting publicly.

**Contents:** [Quick start](#quick-start) · [Using it](#using-it) · [Problems](#problems) · [Multiple choice](#multiple-choice) · [How the judge works](#how-the-judge-works) · [Progress](#progress) · [Settings](#settings) · [Project layout](#project-layout) · [Adding content](#adding-content) · [Troubleshooting](#troubleshooting)

## Quick start

You need:

- [Node](https://nodejs.org) 24 or later
- g++ 13 or later, and python3. On Windows these go in WSL: run `wsl --install -d Ubuntu` if you don't have it, then `sudo apt install g++ python3` inside Ubuntu.

```
git clone https://github.com/Dhruv-SH17/Daemon.git
cd Daemon
npm install
npm start
```

Then open http://localhost:4173. Press Ctrl+C in the terminal to stop.

It has been tested on Windows 11 with Node 26, and g++ 15 in WSL Ubuntu. On Linux it runs the judge directly, but that hasn't been tested. macOS isn't supported.

## Using it

1. Pick a problem and write your answer in the editor. It saves as you type.
2. **Run** checks the sample tests. **Submit** checks everything.
3. If you're stuck, reveal the hints one at a time. The editorial asks you to confirm before it opens, until you've solved the problem.
4. Use the multiple choice questions to find weak topics, which the dashboard lists.

| Where | Keys |
|---|---|
| Problem page | Ctrl+Enter to run, Ctrl+Shift+Enter to submit, Escape then Tab to leave the editor |
| Questions | 1 to 4 to answer, Enter for the next question |
| Problem list | / to search |

## Problems

8 easy, 20 medium and 12 hard. [docs/research.md](docs/research.md) explains how the topics were chosen.

| # | Problem | Difficulty | Task |
|---|---|---|---|
| 1 | [RAII File Descriptor](problems/raii-fd/description.md) | Easy | Write a move-only owner for a POSIX file descriptor that closes it exactly once. |
| 2 | [Implement UniquePtr](problems/unique-ptr/description.md) | Easy | Build a smart pointer with a custom deleter, converting moves and no space overhead. |
| 3 | [Fit an Order in Half a Cache Line](problems/struct-layout/description.md) | Easy | Shrink an order struct from 56 to 32 bytes without losing range, and compute struct layouts at compile time. |
| 4 | [Fixed-Point Price Parser](problems/price-parser/description.md) | Easy | Turn decimal price text into integer ticks with strict validation and no floating point. |
| 5 | [Big-Endian Field Reader](problems/endian-reader/description.md) | Easy | Read binary market data fields safely: bounds-checked, correctly swapped and free of undefined behaviour. |
| 6 | [Bit Toolkit and Price Level Bitmap](problems/bit-toolkit/description.md) | Easy | Write the bit tricks behind allocators and order books, then use them to find the next price level. |
| 7 | [Ring Buffer with Raw Storage](problems/ring-buffer/description.md) | Easy | Build a fixed-capacity queue that holds move-only types and can overwrite its oldest item. |
| 8 | [Option Payoff Hierarchy](problems/payoff-hierarchy/description.md) | Easy | Build a polymorphic payoff hierarchy with clone(), and a value type that copies it without slicing. |
| 9 | [Vector with the Strong Exception Guarantee](problems/vector-exception-safety/description.md) | Medium | Build a growable array on raw storage that survives a throwing copy in the middle of a reallocation. |
| 10 | [String with a Small-Buffer Optimisation](problems/small-string/description.md) | Medium | Store short strings inside the object itself, so that they never touch the heap. |
| 11 | [LRU Cache for Reference Data](problems/lru-cache/description.md) | Medium | Cache instrument reference data with O(1) lookup, refresh and eviction. |
| 12 | [Fixed-Capacity Object Pool](problems/object-pool/description.md) | Medium | Hand out and take back objects in constant time, with a free list threaded through the unused slots. |
| 13 | [Bump Arena and Allocator](problems/arena-allocator/description.md) | Medium | Allocate by moving an offset through one block, then plug that into the standard containers. |
| 14 | [Test-and-Test-and-Set Spinlock](problems/spinlock/description.md) | Medium | Build a small spinlock that waits without flooding the cache, with the weakest correct memory orders. |
| 15 | [Bounded Blocking Queue](problems/blocking-queue/description.md) | Medium | Connect many producers and consumers with a mutex and condition variables, and shut down without losing items. |
| 16 | [Lock-Free SPSC Queue](problems/spsc-queue/description.md) | Medium | Pass messages between two threads with two atomic indices and no locks. |
| 17 | [Static Dispatch for a Feed Handler](problems/static-dispatch/description.md) | Medium | Replace a virtual message handler with a concept, requires expressions and if constexpr. |
| 18 | [Rolling High and Low](problems/sliding-window-max/description.md) | Medium | Track the highest and lowest price over a time window in amortised O(1). |
| 19 | [Running Statistics](problems/running-stats/description.md) | Medium | Compute a stable streaming mean and variance, merge partial results, and average ticks that arrive at irregular times. |
| 20 | [Binary Market Data Parser](problems/itch-parser/description.md) | Medium | Parse length-prefixed, big-endian messages from a byte buffer without ever reading out of bounds. |
| 21 | [A/B Feed Arbitration](problems/feed-arbitration/description.md) | Medium | Merge two redundant feeds into one ordered stream, with bounded buffering and gap handling. |
| 22 | [Flat Hash Map for Order Ids](problems/flat-hash-map/description.md) | Medium | Build an open-addressing map with linear probing and backward-shift deletion. |
| 23 | [Cache-Friendly Matrix Multiply](problems/cache-blocking/description.md) | Medium | Make a matrix product several times faster by changing the order in which it reads memory. |
| 24 | [Struct of Arrays and a Branchless Filter](problems/soa-filter/description.md) | Medium | Split trades into columns, then filter and total them without a branch per trade. |
| 25 | [Implied Volatility Solver](problems/implied-vol/description.md) | Medium | Invert Black-Scholes with Newton's method, safeguarded by bisection so that it can't diverge. |
| 26 | [Monte Carlo Option Pricer](problems/monte-carlo/description.md) | Medium | Price a European option by simulation, with antithetic variates and an honest standard error. |
| 27 | [Implement Optional](problems/optional/description.md) | Medium | Hold a value or nothing, without the heap, and stay trivially destructible when the value type is. |
| 28 | [Type Lists and a Compile-Time Dispatch Table](problems/type-list/description.md) | Medium | Search and edit lists at compile time, then use one to generate a lookup table that dispatches binary messages. |
| 29 | [Limit Order Book](problems/order-book/description.md) | Hard | Maintain price levels and time priority with O(1) cancels, however deep the queue is. |
| 30 | [Price-Time Priority Matching Engine](problems/matching-engine/description.md) | Hard | Match limit, market, IOC and FOK orders, and emit an exact sequence of events. |
| 31 | [SharedPtr and WeakPtr](problems/shared-ptr/description.md) | Hard | Build reference-counted pointers with atomic counts, a type-erased deleter and a race-free weak lock. |
| 32 | [Bounded MPMC Queue](problems/mpmc-queue/description.md) | Hard | Let many producers and consumers share one ring buffer, using a sequence number in each slot. |
| 33 | [Seqlock for Market Quotes](problems/seqlock/description.md) | Hard | Publish the latest quote to many readers without ever making the writer wait, and without a data race. |
| 34 | [Lock-Free Stack Without ABA](problems/lock-free-stack/description.md) | Hard | Build a Treiber stack over a fixed node pool, with a version tag packed beside the index to defeat ABA. |
| 35 | [Thread Pool with Futures](problems/thread-pool/description.md) | Hard | Run move-only tasks on worker threads, pass results and exceptions through futures, and shut down cleanly. |
| 36 | [Move-Only Function Without Allocation](problems/inplace-function/description.md) | Hard | Type-erase any callable into a fixed buffer, with a hand-written vtable and compile-time size checks. |
| 37 | [Edge-Triggered Epoll Frame Reader](problems/epoll-reader/description.md) | Hard | Reassemble length-prefixed frames from many non-blocking descriptors with edge-triggered epoll. |
| 38 | [Low-Latency Async Logger](problems/async-logger/description.md) | Hard | Log raw values from the critical path in a few nanoseconds, and leave the formatting to a background thread. |
| 39 | [Hierarchical Timer Wheel](problems/timer-wheel/description.md) | Hard | Schedule, cancel and fire many timers in O(1) each, with a defined firing order. |
| 40 | [SIMD FIX Field Indexer](problems/simd-fix-parser/description.md) | Hard | Use AVX2 to find the delimiters in a FIX message and index its fields. |

## Multiple choice

| Topic | Questions |
|---|---|
| C++ language | 14 |
| Concurrency and the memory model | 13 |
| CPU and caches | 12 |
| Memory management | 10 |
| C++ object model | 10 |
| Operating systems and Linux | 9 |
| Templates and concepts | 8 |
| Undefined behaviour | 8 |
| Data structures | 6 |
| Networking | 6 |
| Trading and numerics | 4 |

20 are easy, 50 medium and 30 hard.

## How the judge works

The server passes your code to `judge/judge.py`, which compiles it in WSL as C++20 along with the problem's `tests.cpp`, and starts one process per test. **Run** uses the sample tests. **Submit** uses them all.

- Functional tests run with AddressSanitizer, UndefinedBehaviorSanitizer and leak detection.
- Thread tests run with ThreadSanitizer.
- Speed tests run at `-O2` with no sanitizers. Close heavy programs first, since they affect the timing.

Thread and speed tests are skipped until the functional tests pass. Submissions run one at a time.

The judge is not a sandbox: your code runs with your own permissions. The server only listens on this computer and refuses requests from other websites. Don't expose it to a network.

## Progress

Everything is in `data/progress.json`: your code, submissions and answers. Copy that file to back it up.

- **Reset progress**, at the bottom of the dashboard, keeps a copy as `data/progress.backup-<time>.json`. To go back to it, stop the server and rename it to `progress.json`.
- If the file is ever damaged, it's kept as `data/progress.damaged-<time>.json`, and the site tells you.

Hints shown, the timer, the theme and the layout are kept in the browser.

## Settings

Set these as environment variables before `npm start`. In PowerShell, for example: `$env:PORT=5000; npm start`.

| Variable | Default | Purpose |
|---|---|---|
| `PORT` | `4173` | Port the site runs on |
| `DATA_DIR` | `data` | Folder where progress is kept |
| `WSL_DISTRO` | `Ubuntu` | WSL distribution that runs the judge |

## Project layout

| Path | Contents |
|---|---|
| `server.js`, `lib/` | Web server, content loading and saved progress |
| `public/` | The site: plain JavaScript modules and CSS, with no build step |
| `judge/` | `judge.py` compiles and runs answers, and `harness.hpp` is the test framework |
| `problems/` | One folder per coding problem |
| `mcq/` | Multiple choice questions, one JSON file per topic |
| `scripts/validate.js` | Checks every problem and question |
| `docs/` | Research notes and the authoring guide |

## Adding content

Problems are folders in `problems/`, and questions are JSON files in `mcq/`. `docs/authoring.md` describes both. Reload the page to see changes. Check them with:

```
npm run validate                    # everything
npm run validate -- spsc-queue      # one problem
npm run validate -- cpu.json        # one question file
```

For each problem, this checks that the reference solution passes, and that the starter code and several deliberately wrong solutions fail.

Anything unfinished is left out, and listed at the bottom of the dashboard.

## Troubleshooting

- **The judge couldn't run.** Check that `wsl -d Ubuntu -- g++ --version` and `wsl -d Ubuntu -- python3 --version` both work. If the distribution has another name (see `wsl -l`), set `WSL_DISTRO`. If WSL has stopped responding, run `wsl --shutdown` and try again.
- **The first run is slow.** WSL is starting. Later runs are quicker.
- **Port already in use.** The site may already be running in another terminal. Otherwise set `PORT`, for example `$env:PORT=5000; npm start` in PowerShell.
- **"Unknown host".** Use `localhost` or `127.0.0.1` in the address, not the computer's name.
- **A blank page or missing files.** Run `npm install`.
