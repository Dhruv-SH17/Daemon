<p align="center"><img src="public/icon.svg" width="112" alt="Daemon logo"></p>
<h1 align="center">Daemon</h1>
<p align="center">Practice for C++ systems and quant developer interviews, with a judge that runs on your own computer.</p>

![A coding problem in Daemon, with the description on the left and the editor on the right](docs/images/problem.png)

Daemon is a local website with:

- **103 lessons** in 15 tracks, from object lifetime to system design. Each has a short explanation, quick checks and links to drills. There are 593 checks and 275 drills, which are small coding exercises marked by the same judge.
- **82 coding problems**: 65 in C++, from smart pointers to lock-free queues and a matching engine, 11 in Python, on market data and option pricing, and 6 in SQL. In a few, you write the tests, and they have to catch broken versions. Each has starter code, clear requirements, hints, related practice links, and an editorial with a full solution. The judge checks for wrong answers, memory errors, leaks, undefined behaviour, data races and slow code.
- **A project** in six stages: a trading system that reads market data, keeps order books, quotes, controls its risk and measures its own latency. Each stage builds on your code from the ones before.
- **Six debugging exercises**, each with 300 to 500 lines of somebody else's code. You review it, compare your notes with what's really wrong, then fix it.
- **200 multiple choice questions** on C++, data structures, algorithms, concurrency, CPUs, Linux, networking and trading. Every option has an explanation, and the ones you get wrong go on a list to retry.
- **Review**, which brings back what you've answered or solved after a few days, then weeks and months. Mistakes come back the next day.
- **Mock interviews** of five kinds, against the clock. Hints and solutions are hidden, and your answers are marked at the end.
- **Behavioural interviews**: write your stories down, then practise 27 common questions aloud against a timer.
- **4 interviews that change as you go**: you solve a problem, then the interviewer asks for more, such as thread safety or 10 times the volume.
- **10 puzzles** that start vague and don't follow a known pattern. You ask for what's missing, solve it, and then a new restriction breaks your answer. Each says at the top what to know first.

Your code, submissions and answers are saved on your computer. After installation, it works offline. It's built for one person, not for hosting publicly.

**Contents:** [Quick start](#quick-start) · [Using it](#using-it) · [Lessons](#lessons) · [Review](#review) · [Mock interviews](#mock-interviews) · [Problems](#problems) · [The project](#the-project) · [Puzzles](#puzzles) · [Debugging](#debugging) · [Multiple choice](#multiple-choice) · [How the judge works](#how-the-judge-works) · [Progress](#progress) · [Settings](#settings) · [Project layout](#project-layout) · [Adding content](#adding-content) · [Troubleshooting](#troubleshooting)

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

The Python problems, and the drills and debugging exercise in Python, also need NumPy and pandas. This installs them in WSL, in a folder of their own (`~/.local/share/daemon-python`, about 150 MB), and leaves the system's Python alone:

```
npm run setup-python
```

It has been tested on Windows 11 with Node 26, and g++ 15 in WSL Ubuntu. On Linux it runs the judge directly. That has been tested on Ubuntu 26.04 with Node 24, with a few exercises. For a Mac, see below.

### On a Mac

The site doesn't run properly on macOS itself. The judge and some exercises need Linux, and `g++` on a Mac is really Apple's Clang. So run the whole site in a small Ubuntu virtual machine, and open it in your Mac's browser as usual. [Lima](https://lima-vm.io) does this for free. You need [Homebrew](https://brew.sh) and about 10 GB of disk space.

The site has been tested on Ubuntu, but nobody has tried these steps on a real Mac yet.

1. In the Mac's Terminal, install Lima, create the virtual machine and open a shell in it. The first start downloads Ubuntu, so it takes a few minutes.

   ```
   brew install lima
   limactl start --name=daemon --cpus=4 --memory=6 --tty=false template:ubuntu-26.04
   limactl shell daemon
   ```

2. You're now in Ubuntu. Install what the site needs:

   ```
   cd ~
   sudo apt update
   sudo apt install -y curl git g++ python3
   curl -fsSL https://deb.nodesource.com/setup_24.x -o nodesource_setup.sh
   sudo -E bash nodesource_setup.sh
   sudo apt install -y nodejs
   ```

3. Still in Ubuntu, get the site and start it:

   ```
   git clone https://github.com/Dhruv-SH17/Daemon.git
   cd Daemon
   npm install
   npm run setup-python
   npm start
   ```

4. Open http://localhost:4173 in the Mac's browser. Lima passes it through to Ubuntu.

To stop, press Ctrl+C, type `exit`, then run `limactl stop daemon`. To start again another day:

```
limactl start daemon
limactl shell daemon
cd ~/Daemon && npm start
```

A few things are different on a Mac:

- **Your progress is inside the virtual machine**, in `~/Daemon/data`. `limactl delete daemon` deletes it too, so copy that folder out first.
- **Four exercises need an Intel processor**: Sum with AVX2, Count a Byte with AVX2, Find the First Price Above a Limit and SIMD FIX Field Indexer. They won't compile on a Mac with Apple silicon (M1 or later). In the Test-and-Test-and-Set Spinlock problem, delete the `immintrin.h` line and use `std::this_thread::yield()` from `<thread>` where it asks for `_mm_pause()`. Questions and lessons describe x86-64 unless they say otherwise.
- **Use Cmd or Ctrl** for running, submitting and searching.
- **`npm run connect-claude` won't work**, because the Claude app is on the Mac and the site is in Ubuntu.

## Using it

1. Open the Roadmap. Read the next lesson, answer its checks and do its drills. Or go straight to a problem.
2. For a drill or problem, write your answer in the editor. It saves as you type.
3. **Run** checks the sample tests. **Submit** checks everything.
4. If you're stuck, reveal the hints one at a time. The editorial asks you to confirm before it opens, until you've solved the problem.
5. Use the multiple choice questions to find weak topics, which the dashboard lists.
6. Do what's due under Review each day, before anything new.
7. Take a mock interview when you want practice under time pressure.

| Where | Keys |
|---|---|
| Problem or drill page | Ctrl+Enter to run, Ctrl+Shift+Enter to submit, Escape then Tab to leave the editor |
| Questions | 1 to 4 to answer, Enter for the next question |
| Problem list | / to search |
| Anywhere | Ctrl+K to search lessons, exercises, interviews and your notes |

## Lessons

A lesson is done when its checks are right and its drills are solved. The full problems don't count towards it. The lesson page says what's left. Each has a box for your own notes, which saves as you type.

The **Roadmap** puts every lesson in one order for a trading firm interview. The likeliest topics come first, and each lesson comes after the ones it needs. Its six stages are foundations, core interview topics, Linux and performance, trading systems, Python with data and markets, and depth. Each stage says how long it takes, and which drills and problems to do first if time is short.

The mock interviews are on the Roadmap too, each at the point where you've covered most of what it asks. You can start one early, but the site checks that you mean to. So are the puzzles, each after the lessons that teach what it needs. A link at the top shows the lessons by topic instead.

| Track | Lessons | Checks | Drills | About |
|---|---|---|---|---|
| C++ | 13 | 54 | 40 | Object lifetime, ownership, templates and what the compiler does with your code. |
| CPU and memory | 10 | 60 | 26 | Why the same algorithm can run ten times slower, and how to write code that the hardware likes. |
| Concurrency | 7 | 34 | 25 | From a first data race to lock-free structures you can defend line by line. |
| Algorithms and LeetCode patterns | 9 | 27 | 34 | The patterns behind most coding screens, and how to recognise them quickly. |
| Probability and expected value | 7 | 96 | 8 | Counting, conditioning, expectation and betting games, done quickly and out loud. |
| Data structures and trading systems | 5 | 25 | 17 | Containers built from nothing, then the parts of a trading system that use them. |
| Markets and options | 4 | 30 | 13 | The trading knowledge a developer is expected to have. |
| Statistics and research | 6 | 36 | 11 | Regression, time series and backtests, and the ways that each can fool you. |
| Operating systems and Linux | 9 | 54 | 24 | What the kernel does for you, what it costs, and how to keep it out of the way. |
| Networking | 7 | 41 | 22 | From an Ethernet frame to a strategy, and every delay on the way. |
| Python and tools | 8 | 46 | 17 | Measuring, debugging, building and scripting. |
| SQL and databases | 5 | 25 | 11 | Asking a database the right question, and knowing why the answer was slow or wrong. |
| Testing and code design | 4 | 21 | 11 | Code that other people can trust, change and review. |
| Maths for quants | 3 | 16 | 5 | The linear algebra, numerical methods and stochastic calculus that quant interviews lean on. |
| System design and the interview | 6 | 28 | 13 | Designing whole systems, and showing your thinking while you do it. |

A few drills belong to two lessons, so the drills add up to slightly more than 275.

## Review

| | Comes back after |
|---|---|
| Checks and questions | 3, 7, 16, 35, then 90 days, moving on each time you're right |
| Checks and questions you got wrong | 1 day, then from the start |
| Drills you solved | 7, 21, 60, then 150 days, from the starter code |
| Coding problems you add | The number of days you choose, from 1 to 365 |

A session has up to 20 questions and 2 drills, with past mistakes first. Answering early doesn't change the date. The dates are worked out from your saved answers, so earlier work counts too.

### Your own timers

To check that you've really learnt a coding problem, choose how many days to wait before you see it again. Press **Review later** on any problem, drill, debugging exercise or project stage, or add it on the Review page. You can also add a problem from somewhere else, such as LeetCode, by typing its name and, if you like, a link.

It stays hidden until that day, apart from a closed list of what's waiting. Then it's under **Your coding problems**, and opens with the starter code. It's finished when your code is accepted, or for a problem from elsewhere, when you press **Solved it**. Until then it stays due, unless you change its timer. A timer on a drill replaces the drill's usual schedule until you've solved it again.

## Mock interviews

| Interview | What you get |
|---|---|
| Coding screen | Two short exercises and one full problem on algorithms and data structures |
| C++ and systems | Ten questions, then two exercises on C++, hardware, concurrency, Linux or networking |
| Probability | Ten probability and expected value questions with typed answers |
| Statistics and research | Ten questions on regression, overfitting, backtests and time series |
| Full interview | Five probability questions, eight on C++ and systems, a short exercise and a full problem |

All the code is in C++. The clock keeps running once you start. New material is chosen first, and the results list the lessons to go over.

### Interviews that change as you go

These are on the same page. Each starts with a small problem. When your code passes, or you move on, the interviewer changes what it has to do, and you carry on from your own code. If you hadn't solved a part, you get a working version to continue from.

| Interview | How it changes | Parts | Minutes |
|---|---|---|---|
| Price alerts | A simple scan, then many more alerts, callbacks from several threads, and 10 times the trades | 4 | 57 |
| Positions and P&L | Sums, then repeated and corrected fills, past positions, and consistent reports across threads | 4 | 50 |
| Recent trades | An average price, then the high and low, then a fixed amount of memory | 3 | 38 |
| Order throttle | A rate limit, then cancels first, then merged price changes | 3 | 38 |

Each part also has a question to answer in words. The report at the end shows your answers next to the points that a good one covers. Later tests include what the earlier parts asked for.

### Behavioural interviews

**Behavioural**, on the same page, is where you prepare for "tell me about a time when". Write each story down once, in parts: the situation, what you did, and how it ended. Then practise: you get a question, choose a story, and tell it aloud against the clock. The page shows which kinds of question you don't have a story for yet.

Stories are kept when you reset your progress.

## Problems

10 easy, 39 medium and 33 hard. Numbers 62 to 71 and 85 are in Python, 72 to 77 are in SQL, and the rest are in C++. In 81 and 82, you write the tests. The numbers set the order on the site, and a few are unused. [docs/research.md](docs/research.md) explains how the topics were chosen.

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
| 41 | [Variant and Visit](problems/variant/description.md) | Hard | Store one of several types in the same bytes, and dispatch on whichever is there. |
| 42 | [Vector with Inline Storage](problems/small-vector/description.md) | Medium | Keep the first few elements inside the object, and only move to the heap when they no longer fit. |
| 43 | [Intrusive Doubly Linked List](problems/intrusive-list/description.md) | Medium | Link objects through hooks inside them, so that they can join, leave and move between lists without allocating. |
| 44 | [Writer-Priority Reader-Writer Lock](problems/writer-priority-lock/description.md) | Medium | Build a shared lock that never starves writers, with a timed lock and an atomic downgrade. |
| 45 | [Epoch-Based Reclamation](problems/epoch-reclamation/description.md) | Hard | Delete objects from a lock-free structure only when no reader can still hold a pointer to them. |
| 49 | [Shell Pipeline Runner](problems/pipeline-runner/description.md) | Hard | Run programs connected by pipes, feed the first and drain the last without deadlock, and collect every exit status. |
| 50 | [Currency Arbitrage Loop](problems/currency-arbitrage/description.md) | Hard | Find a loop of currency trades that ends with more than it started with. |
| 51 | [Schedule the Strategy Windows](problems/strategy-windows/description.md) | Medium | Choose non-overlapping trading windows with the highest total profit, and say which ones. |
| 52 | [Rolling Median Price](problems/rolling-median/description.md) | Hard | Keep the median of the last k prices, in logarithmic time per price. |
| 53 | [Split an Order for the Fastest Fill](problems/parallel-fill/description.md) | Medium | Divide a huge order between venues so that the last fill comes as early as possible. |
| 54 | [Symbol Search by Volume](problems/symbol-search/description.md) | Medium | Suggest the three most traded symbols for a prefix, while volumes keep changing. |
| 55 | [Critical Path of a Start-Up](problems/critical-path/description.md) | Medium | Find how soon a trading system can be ready, and which chain of stages decides it. |
| 56 | [Spread Network](problems/spread-network/description.md) | Hard | Infer price differences between contracts from quoted spreads, and reject contradictions. |
| 57 | [Compile a Trading Formula](problems/formula-evaluator/description.md) | Hard | Parse an arithmetic formula once, then evaluate it many times with new market data. |
| 58 | [Cheapest Execution Schedule](problems/execution-schedule/description.md) | Hard | Sell a position over several time slots, balancing market impact, fees and risk. |
| 59 | [Fastest Route Within a Budget](problems/route-within-budget/description.md) | Hard | Find the lowest-latency route whose total fee stays within a budget. |
| 60 | [Reliable UDP Receiver with NAKs](problems/nak-receiver/description.md) | Hard | Turn lossy datagrams into an ordered stream by asking for what's missing, on a schedule, and giving up when you must. |
| 61 | [Crash-Safe Key-Value Store](problems/wal-kv-store/description.md) | Hard | Build a store with a write-ahead log, atomic batches and checkpoints that survives a crash at any moment. |
| 62 | [Rolling Statistics Without a Loop](problems/rolling-window-statistics/description.md) | Medium | Compute a rolling mean and variance in NumPy, with missing values, in time that doesn't depend on the window. |
| 63 | [Clean a Raw Tick File](problems/clean-tick-file/description.md) | Medium | Turn a messy file of trades into one you can trust, with an exact rule for every kind of mess. |
| 64 | [Classify Trades as Buys or Sells](problems/classify-trades/description.md) | Medium | Join each trade to the quote in force just before it, then work out which side started the trade. |
| 65 | [Session Bars From Trades](problems/session-bars/description.md) | Medium | Build open, high, low, close and volume bars for each trading session, including the bars where nothing traded. |
| 66 | [VWAP and Participation by Day](problems/vwap-and-participation/description.md) | Easy | Summarise the market and your own fills by symbol and trading day, and compare the two. |
| 67 | [Vectorised Backtest With Costs](problems/vectorised-backtest/description.md) | Medium | Turn daily target weights into returns after costs, without using a price before it was known. |
| 68 | [Volatility From Irregular Prices](problems/irregular-volatility/description.md) | Hard | Estimate a volatility that forgets old data by time rather than by count, from prices that arrive whenever they like. |
| 69 | [Reconcile Fills With the Broker](problems/reconcile-fills/description.md) | Easy | Compare your record of the day's fills with the broker's, and list everything that doesn't agree. |
| 70 | [Correlations From Uneven Ticks](problems/asynchronous-correlation/description.md) | Hard | Sample many symbols on one clock, then correlate each pair over the times when both have a fresh price. |
| 71 | [Adjust Prices for Splits and Dividends](problems/adjust-prices/description.md) | Hard | Turn raw closing prices into a series whose returns are what a holder of the stock really earned. |
| 72 | [Daily Desk Report](problems/sql-desk-report/description.md) | Medium | One query across four tables that reports orders, fill rate, notional and top trader for every desk. |
| 73 | [Sector Leaders](problems/sql-sector-leaders/description.md) | Medium | Rank the best returns in each sector every day, with ties and missing sectors handled properly. |
| 74 | [Find the Feed's Sessions](problems/sql-feed-outages/description.md) | Medium | Turn a table of heartbeats into connected sessions, the classic gaps and islands problem. |
| 75 | [As-Of Join in SQL](problems/sql-trades-and-quotes/description.md) | Hard | Match each trade with the quote that was in force at the time, fast enough for a large quotes table. |
| 76 | [Minute Bars Without Holes](problems/sql-minute-bars/description.md) | Hard | Build price bars from trades, and fill the minutes when nothing traded. |
| 77 | [First In, First Out Profit](problems/sql-fifo-pnl/description.md) | Hard | Match every sale with the purchases it closes, oldest first, without a loop. |
| 78 | [A Lazy Generator](problems/lazy-generator/description.md) | Medium | Write a coroutine type whose values can be read in a range-based for loop. |
| 79 | [Coroutine Tasks and an Event Loop](problems/coroutine-event-loop/description.md) | Hard | Write tasks that can wait for each other and for a timer, all on one thread. |
| 80 | [Implement Expected](problems/expected-from-scratch/description.md) | Hard | A value or an error in one object, with safe assignment and calls that chain. |
| 81 | [Write the Tests: Position Keeper](problems/test-the-position-keeper/description.md) | Medium | Design a test suite that accepts every correct profit-and-loss calculator and catches ten broken ones. |
| 82 | [Write the Tests: Sequence Set](problems/test-the-sequence-set/description.md) | Hard | Use a simple model and random operations to catch nine subtle bugs in a set of merged ranges. |
| 83 | [Make a Session Monitor Testable](problems/testable-session-monitor/description.md) | Medium | Rebuild a heartbeat monitor around an injected clock and link, so that minutes of silence take no time to test. |
| 84 | [Untangle the Order Router](problems/untangle-the-order-router/description.md) | Medium | Replace nested conditionals with a table of named rules, and keep every odd behaviour. |
| 85 | [American Put on a Grid](problems/american-put-grid/description.md) | Hard | Price European and American puts for many spots at once, by solving the Black-Scholes equation backwards in time. |

## The project

| # | Stage | What you build |
|---|---|---|
| 1 | [Feed Handler](project/feed-handler/description.md) | One ordered stream of messages from two lossy lines of packets |
| 2 | [Order Books](project/order-books/description.md) | The book of every instrument, and when it can't be trusted |
| 3 | [Quoting Strategy](project/quoting-strategy/description.md) | Where to bid and offer, given the book and your position |
| 4 | [Order Manager and Risk](project/order-manager/description.md) | Live orders that follow the strategy, within hard limits |
| 5 | [The Whole System](project/trading-system/description.md) | All four connected, trading against a simulated exchange |
| 6 | [Threads and Latency](project/threads-and-latency/description.md) | A thread of its own behind a lock-free queue, and latency percentiles |

Each stage is compiled with your latest accepted code for the stages before it, or the reference code for any you haven't solved, so you can do them in any order. The **Files** tab shows what's included, and can switch to the reference code to find out which stage a problem is in.

To take the finished system with you:

```
npm run export-project -- ../trading-system
```

This writes a new folder with CMake, the tests for every stage, and a program that trades and then measures latency. Its README says which parts are your code and which are reference code.

## Puzzles

Trading firms often start with a vague problem, then add a restriction that breaks your answer. Each puzzle works that way. The top says what to know first, with links to the lessons. The prompt leaves details out on purpose, so decide what you'd ask, then hear the interviewer's answers. What changes next stays hidden until you get there. You can take a puzzle with or without a clock. They're original, in the style that firms and candidates describe.

| Puzzle | What you do first | Minutes |
|---|---|---|
| Candles | Say which candles go out each second | 45 |
| Whose clock is wrong? | Compare the logs of two machines whose clocks disagree | 50 |
| The copy and paste editor | Say which character is at one position after some edits | 45 |
| When does it break? | Find the load at which a system fails, in few tries | 47 |
| The ticket machine | Hand out every ticket once, in an order that looks random | 53 |
| How busy are we? | Count the events in the last few seconds | 57 |
| A fair split | Share a filled order between clients | 45 |
| Four kilobytes | Hand out memory from one small buffer | 50 |
| An array that grows | Write a growing array | 52 |
| Two servers disagree | Find out whether two servers hold the same trades | 55 |

The later parts aren't listed, because finding out is the point.

### Interview with Claude

Claude can give you a puzzle as a spoken interview:

1. Run `npm run connect-claude` once, if you haven't, and restart the Claude desktop app. See [Asking Claude about your progress](#asking-claude-about-your-progress).
2. On the Puzzles page, press **Interview with Claude**, then **Copy the prompt**. Paste it into a new chat in Claude, and send it.
3. When Claude says it's ready, turn on voice mode. Talk to it as you would to an interviewer, and write your code on the site. Claude can read it as you type.
4. At the end, press **End puzzle**, and paste the results that Claude writes into the page that opens.

Claude gives scores from 1 to 4 and its notes, but the site decides. A pass needs the site's tests to accept your code for parts 1 and 2, an average of at least 3, and no score of 1.

If voice mode can't use the connection, or you're on your phone, copy the full prompt instead. It has the script and the solutions in it, so don't read it, and paste your code into the chat when Claude asks.

## Debugging

Reading unfamiliar code is part of the job, and of many interviews. In each exercise, a report says what's going wrong. The code compiles, and most of it is right.

| # | Exercise | Difficulty | Language | Task |
|---|---|---|---|---|
| 1 | [The Position Keeper That Slows Down](debugging/slow-position-keeper/description.md) | Easy | C++ | A position keeper is quick at the open and hopeless by the afternoon. Find what grows with the day. |
| 2 | [The Risk Gate That Goes Over Its Limit](debugging/racy-risk-gate/description.md) | Medium | C++ | Every access looks locked, but the account still goes over its limit, and shutting down sometimes hangs. |
| 3 | [The Feed Client That Forgets Names](debugging/dangling-feed-client/description.md) | Hard | C++ | Names turn into parts of other messages, and alerts go missing. Follow who owns what, and for how long. |
| 4 | [The Gateway with a Slow 1%](debugging/gateway-tail-latency/description.md) | Medium | C++ | The average is fine and the load test looks good, but some orders take milliseconds. Fix the gateway, and the test that missed it. |
| 5 | [The Blotter That Disagrees with Itself](debugging/blotter-that-disagrees/description.md) | Medium | C++ | The positions don't match the trades that they're made of. Fix the bugs, and the design that lets them happen. |
| 6 | [The Backtest That's Too Good](debugging/backtest-too-good/description.md) | Hard | Python | A momentum strategy has a Sharpe ratio of 33, on random prices. Find where it sees the future, and make it fast. |

1. Read the code, and put a note on each line that you think is wrong, with what kind of problem it is and why.
2. Compare your notes with the findings. The comparison only looks at line numbers, so check your reasoning against the explanation too.
3. Fix the code and submit it. The judge tests the behaviour, and the speed where it matters.

The findings, editorials and solutions are in the same folders as the descriptions, so open the exercises on the site if you don't want to see them.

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

The server passes your code to `judge/judge.py`, which compiles it in WSL as C++20 along with the `tests.cpp` of the problem or drill, and starts one process per test. **Run** uses the sample tests. **Submit** uses them all.

- Functional tests run with AddressSanitizer, UndefinedBehaviorSanitizer and leak detection.
- Thread tests run with ThreadSanitizer.
- Speed tests run at `-O2` with no sanitizers. Close heavy programs first, since they affect the timing.

Thread and speed tests are skipped until the functional tests pass. Submissions run one at a time.

Python answers run in the same way with `tests.py`: one process per test, on Python 3.14 or whichever version WSL has, with NumPy and pandas from `npm run setup-python`. Memory and thread checks don't apply to them.

SQL answers run on SQLite, which comes with Python, so they need no set-up. Each test builds a small database in memory, runs your query, and compares the columns and rows. Some also check the query plan, to see that an index is used.

The judge is not a sandbox: your code runs with your own permissions. The server only listens on this computer and refuses requests from other websites. Don't expose it to a network.

## Progress

Everything is in `data/progress.json`: your code, submissions, answers, mock and real interviews, stories, notes and interview date.

- **Backups** are made for you. Before your first change each day, the site copies the file to `data/backups/`, and deletes copies more than a week old. A copy stays longer if it has finished work that isn't anywhere else. To go back to one, stop the server, copy it over `data/progress.json`, and start again. They're on the same disk, so copy the `data` folder somewhere else now and then.
- **Reset progress**, at the bottom of the dashboard, keeps your notes, stories, log of real interviews, interview date and review timers, and a copy of the rest as `data/progress.backup-<time>.json`. To go back to it, stop the server and rename it to `progress.json`.
- If the file is ever damaged, it's kept as `data/progress.damaged-<time>.json`, the newest backup is put back, and the site tells you.

Hints shown, the timer, the theme, the layout and whether the firm logos show are kept in the browser.

The menu at the top right changes the theme, for the site and for code. The default follows your system's light or dark setting. The others are Dracula, One Dark, Tokyo Night, Catppuccin Mocha and Gruvbox, which has a red accent, and three near-black ones with softer text for a dark room: Midnight, Ember, which is warm and low in blue, and Deep Forest.

For motivation, logos of trading firms and funds can drift up the left of the Roadmap. They're off to begin with. On a wide screen, **Show firm logos** at the top of that page turns them on. They stay still if your system is set to reduce motion, and pause while the pointer is over them. The logos are trademarks of their owners, who have nothing to do with this project.

### Asking Claude about your progress

The Claude desktop app can read your progress, so you can ask it things like "Where am I on my roadmap?" or "Which topics am I weakest at?". To connect it:

```
npm run connect-claude
```

Then quit Claude fully (right-click its icon next to the clock, then Quit) and open it again. The site doesn't have to be running.

- Claude can only read. It can't change your progress, code or answers.
- It can see your progress, weak topics, what's due and what's next, lessons, exercises, your latest submissions, wrong answers, finished interviews, behavioural stories, log of real interviews, notes, interview date and the plan for each day.
- It isn't given the answers to checks you haven't answered, or the solutions to code you haven't solved. While a timed interview is running, it can't open lessons, exercises or the interview. The exception is a puzzle that it's giving you as an interview: then it can read the script and your code.
- What it reads goes to Anthropic, like anything else in a chat with Claude.

If you move this folder, run the command again. To disconnect it, run `npm run connect-claude -- --remove`. Both keep a copy of the app's old settings.

### Planning your time

Set your interview date and the hours you have each day on the dashboard. The site picks the topics most likely to come up that fit in the time, with the lessons they need, and lists what to do today and on each day after. It assumes that you're meeting each topic for the first time, so reading a lesson takes three times as long as the site says, and so does writing the code, with at least half an hour for any drill. A topic is a lesson, then the questions on it, then its first drill, which comes to between one and two and a half hours. There are never more than three new lessons in a day. A quarter of each later day is kept free for reviews and for what takes longer, and the last day before the interview has nothing new. Debugging exercises, the trading system and mock interviews are in the plan too, once you've covered what they need. The plan is worked out again as you go, so if you miss a day it changes to fit. It also shows what there isn't time for.

### Logging real interviews

After a real interview, open **Mock interviews**, then **Your real interviews**, or go to `/interviews`. Record the firm, the date, the round, each question you were asked and how it went. The site suggests lessons for each question from its words, without sending anything anywhere, and you can change them. The page then shows which topics keep coming up and how they went. Search finds your interviews and their questions.

The log is kept when you reset your progress. If you've connected Claude, it can read the log and go through it with you.

### An overview file

For a summary to use somewhere else:

```
npm run overview
```

This writes `overview.md`: every lesson, drill, problem, debugging exercise and project stage with its time and status, the hours left in each part, weak topics, and reviews due. It has no code or answers. Give it to Claude, or whoever helps you plan, and run it again when you've made progress.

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
| `judge/` | `judge.py` compiles and runs answers. `harness.hpp` and `harness.py` are the test frameworks |
| `learn/` | One folder per lesson, `tracks.json`, which groups them by topic, and `path.json`, which sets the Roadmap |
| `drills/` | One folder per drill |
| `project/` | One folder per stage of the trading system, and the headers that they share |
| `templates/` | The CMake files and replay program that the exported project starts from |
| `problems/` | One folder per coding problem |
| `debugging/` | One folder per debugging exercise |
| `interviews/` | One folder per interview that changes as you go, with a folder for each part |
| `puzzles/` | One folder per puzzle, in the same format, with what to know first and what the interviewer says when asked |
| `mcq/` | Multiple choice questions, one JSON file per topic |
| `behavioural/` | The questions for behavioural practice |
| `scripts/validate.js` | Checks every lesson, drill, problem, debugging exercise, project stage and question |
| `scripts/export-project.js` | Writes the finished trading system to a folder of its own |
| `scripts/overview.js` | Writes `overview.md`, a summary of the site and your progress |
| `scripts/connect-claude.js` | Connects the Claude desktop app, which then starts `scripts/mcp.js` to read your progress |
| `scripts/setup-python.js` | Installs NumPy and pandas for the judge |
| `docs/` | Research notes and the authoring guide |

## Adding content

Lessons, drills, problems and debugging exercises are folders in `learn/`, `drills/`, `problems/` and `debugging/`, and multiple choice questions are JSON files in `mcq/`. `docs/authoring.md` describes them all. Reload the page to see changes. Check them with:

```
npm run validate                    # everything
npm run validate -- spsc-queue      # one problem, drill, debugging exercise or project stage
npm run validate -- smart-pointers  # one lesson, with its drills
npm run validate -- cpp             # one track
npm test                            # the review schedule, mock interviews, project files, overview, notes and stories
npm run validate -- cpu.json        # one question file
npm run validate -- price-alerts    # one interview, or one part of it with price-alerts/2. Puzzles are the same
```

For each problem, drill, exercise and stage, this checks that the reference solution passes, and that the starter code and several deliberately wrong solutions fail.

Anything unfinished is left out, and listed at the bottom of the dashboard.

## Troubleshooting

- **The judge couldn't run.** Check that `wsl -d Ubuntu -- g++ --version` and `wsl -d Ubuntu -- python3 --version` both work. If the distribution has another name (see `wsl -l`), set `WSL_DISTRO`. If WSL has stopped responding, run `wsl --shutdown` and try again.
- **"NumPy and pandas aren't set up yet."** Run `npm run setup-python`.
- **On a Mac, submissions fail or don't compile.** Run the site in Ubuntu, as [On a Mac](#on-a-mac) shows, not in macOS itself.
- **The first run is slow.** WSL is starting. Later runs are quicker.
- **Port already in use.** The site may already be running in another terminal. Otherwise set `PORT`, for example `$env:PORT=5000; npm start` in PowerShell.
- **"Unknown host".** Use `localhost` or `127.0.0.1` in the address, not the computer's name.
- **A blank page or missing files.** Run `npm install`.
