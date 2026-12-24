## Prerequisites

**What you should already know**

- Release-acquire ordering, and what "happens before" means
- What a data race is, and that it's undefined behaviour even if you throw the result away
- What a torn read is

**What to study first**

- [Seqlocks](https://en.wikipedia.org/wiki/Seqlock), as used in the Linux kernel
- [Memory order](https://en.cppreference.com/w/cpp/atomic/memory_order), read closely. This problem depends on the details
- [`std::bit_cast`](https://en.cppreference.com/w/cpp/numeric/bit_cast)
- [Can Seqlocks Get Along with Programming Language Memory Models?](https://web.archive.org/web/2020/https://www.hpl.hp.com/techreports/2012/HPL-2012-68.pdf) by Hans Boehm. It discusses solutions, so read it afterwards if you want the full challenge
- In Daemon: problem 16, Lock-Free SPSC Queue

## Task

One thread publishes the latest quote. Many threads read it. Write a **seqlock** so that the writer never waits for readers, and readers never write to shared memory.

A seqlock keeps a sequence number beside the data. The number is odd while a write is in progress and even otherwise. A reader checks the number before and after copying the data. If it was odd or has changed, the copy may mix two quotes, so the reader throws it away.

```cpp
struct Quote {  // 32 bytes, with no padding
    std::int64_t bid_price, ask_price;
    std::uint32_t bid_size, ask_size;
    std::uint64_t timestamp;
};

class QuoteSeqlock {
public:
    void store(const Quote& quote) noexcept;    // the writer thread only
    bool try_load(Quote& out) const noexcept;   // any thread, one attempt
    Quote load() const noexcept;                // any thread, retries until it succeeds
};
```

## Requirements

- A load that succeeds returns exactly one stored quote, never a mixture.
- Once a thread has loaded a quote, it never loads an older one.
- Whatever the writer did before `store(q)` is visible to any thread whose load returned `q`.
- `store` finishes in a fixed number of steps, whatever the readers do.
- `try_load` returns `false`, and leaves `out` untouched, only if it overlapped a `store`.
- Loads never write to the object. The tests check this by making its memory read-only.
- A new `QuoteSeqlock` holds a quote with every field zero.

## Constraints

- **The code must have no data races under the C++ memory model.** Copying a plain `Quote` while another thread writes it is undefined behaviour, even if you throw the result away. Think about how to store the payload.
- Don't use `atomic_thread_fence`. ThreadSanitizer doesn't support it, and there's a correct answer without it.
- Don't use mutexes, `volatile`, or heap allocation.
- Loads must be at least twice as fast as with a `std::shared_mutex`, with three readers and a writer.

## Example

```cpp
QuoteSeqlock s;
s.store({10'000, 10'100, 5, 7, 1});
Quote q = s.load();  // bid_price == 10'000, ask_price == 10'100, ...
s.try_load(q);       // true: no store is in progress
```

## A limit of the judge

Some wrong memory orders pass these tests. x86 hardware hides most reordering, and ThreadSanitizer reports data races, which atomics can't have. So once your code is accepted, justify each memory order to yourself: what would go wrong if it were relaxed? Then compare your reasoning with the editorial.

## Why this matters

A seqlock suits market data well. There's one writer, readers want only the latest value, and a slow reader must never hold up the feed. The Linux kernel uses the same technique to let programs read the clock.

Many published versions have a data race on the payload, so it makes a good interview question for someone who claims to know the C++ memory model.
