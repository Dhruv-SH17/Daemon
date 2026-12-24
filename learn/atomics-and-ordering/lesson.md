An atomic operation can't be seen half done. That alone isn't enough to pass data between threads. You also need to know **which other writes** the reader is guaranteed to see. That's what the memory order argument controls.

This lesson assumes you know what a data race is. If not, read [Threads and data races](/learn/threads-and-races) first.

## The problem

One thread fills in a price, then sets a flag. Another waits for the flag, then reads the price.

```cpp
int price = 0;
std::atomic<bool> ready{false};

void producer() {
    price = 101;                                    // 1
    ready.store(true, std::memory_order_relaxed);   // 2
}
void consumer() {
    while (!ready.load(std::memory_order_relaxed)) {}  // 3
    use(price);                                        // 4
}
```

This is broken. The flag is atomic, but `relaxed` says nothing about `price`. The compiler may swap lines 1 and 2, and an ARM CPU may make them visible in the other order. The consumer could see `ready == true` and still read 0. In C++ terms, lines 1 and 4 are a data race, so the behaviour is undefined.

## Release and acquire

Change line 2 to `memory_order_release` and line 3 to `memory_order_acquire`, and it's correct.

- **Release** (on a store): everything this thread wrote before the store is visible to whoever acquires it.
- **Acquire** (on a load): if this load reads a value written by a release store, everything written before that store is now visible here.

They only work **as a pair, on the same atomic variable**, and only when the load actually reads the stored value. One way to remember it: release is putting a finished parcel through the letterbox, and acquire is picking it up. Neither does anything alone.

The rule has a name worth using in an interview: the release store **synchronises with** the acquire load, which creates a **happens-before** relationship between lines 1 and 4.

## The orders you'll use

| Order | Use it on | Promise | Typical use |
|---|---|---|---|
| `relaxed` | anything | The operation is atomic, nothing more | Statistics counters |
| `release` | stores | My earlier reads and writes stay before this | Publishing data |
| `acquire` | loads | My later reads and writes stay after this | Reading published data |
| `acq_rel` | read-modify-write | Both of the above | Dropping a reference count |
| `seq_cst` | anything (the default) | As above, plus one global order of all `seq_cst` operations | When two threads each write one variable and read the other |

There's also `consume`. It was never implemented as intended: compilers treat it as acquire. Don't use it.

## What it costs

On x86-64, an ordinary load is already an acquire and an ordinary store is already a release. Both compile to a plain `mov`. The expensive one is a `seq_cst` **store**, which GCC compiles to `xchg`, an instruction that waits for the store buffer to drain. That's roughly 20 cycles instead of about 1.

Read-modify-write operations, such as `fetch_add`, are `lock`-prefixed on x86-64 whatever order you ask for. Relaxed doesn't make them cheaper there. It still lets the compiler reorder the code around them.

On ARM, acquire and release use special instructions (`ldar`, `stlr`), so choosing relaxed can matter more. Code that is wrong but happens to work on x86-64 often fails there.

## Read-modify-write loops

There is no `fetch_max` in C++20. You build any missing operation from `compare_exchange_weak`, which means "if the value is still `expected`, replace it. Otherwise, tell me what it is now":

```cpp
// Doubles a value atomically.
int old = x.load(std::memory_order_relaxed);
while (!x.compare_exchange_weak(old, old * 2, std::memory_order_relaxed)) {}
```

On failure, `old` is updated to the current value, so the loop retries with fresh data. `weak` may also fail for no reason on some CPUs, which is harmless in a loop and cheaper there than `strong`.

## Common mistakes

- **Making the flag relaxed because "it works on my machine".** x86-64 hides the bug until the compiler reorders something.
- **Adding `volatile`.** It gives neither atomicity nor ordering between threads.
- **Two separate atomics that must agree.** Each is atomic, but a reader can see one new and one old. Pack them into one value, or use a lock or a [seqlock](/problems/seqlock).
- **`x = x + 1` on an atomic.** That's a load and then a store, so updates get lost. Use `fetch_add` or `++x`.

## In an interview

Start with `seq_cst` or a mutex, get it correct, then weaken one operation at a time and say what each one pairs with. A good sentence is: "This store is release because it publishes the slot I just wrote, and it pairs with the acquire load in `pop`." If you can't name the partner, the order is probably wrong.
