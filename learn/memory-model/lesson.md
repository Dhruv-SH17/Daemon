You write statements in order, but other threads may not see them happen in that order. The compiler moves code around, and so does the CPU. The **memory model** is the set of rules that says what another thread can see. You need it to explain why lock-free code is correct, and "it works on my machine" isn't an explanation.

You need to know what a data race is, from [Threads and data races](/learn/threads-and-races). The next lesson, [Atomics and memory ordering](/learn/atomics-and-ordering), covers the tools that you use in practice.

## Who reorders?

**The compiler.** It keeps the result the same for *this* thread, and nothing more. It may keep a value in a register, merge two stores, or move a store out of a loop.

**The CPU.** Each core has a **store buffer**, a small queue of writes that haven't reached the cache yet. A store goes into the buffer and the core carries on at once. Other cores can't see it until it drains.

```
 core 0                    core 1
 [store buffer: x=1]       [store buffer: y=1]
        |                         |
        +---- coherent caches ----+     (x and y are both still 0 here)
```

Caches aren't the problem. They're **coherent**: all cores agree on the order of writes to any *one* location. The trouble starts with *two* locations.

## Store buffering

Here's the example to know by heart. `x` and `y` start at 0.

```
thread 1        thread 2
x = 1           y = 1
r1 = y          r2 = x
```

Can both `r1` and `r2` be 0? By interleaving the lines, no: whichever store comes first is seen by the other thread. But on real hardware, yes. Both stores can sit in their store buffers while both loads read the old values.

This isn't a curiosity. Any algorithm in which each thread **writes its own flag, then reads the other's** has this shape. Peterson's lock does, and so do hazard pointers.

## x86-64 and ARM

x86-64 follows **total store order** (TSO). Stores drain in order, a core sees its own stores early, and loads happen in order. That leaves one visible reordering: a store followed by a load of a different location.

ARM is **weakly ordered**. Unless you say otherwise, it may reorder any two accesses to different locations, if neither depends on the other.

| May the second pass the first? | x86-64 | ARM |
|---|---|---|
| load, then load | no | yes |
| load, then store | no | yes |
| store, then store | no | yes |
| store, then load | **yes** | yes |

So publishing data with a flag (store the data, then store the flag) works at the hardware level on x86-64, even with relaxed atomics. On ARM, the reader can see the flag before the data. Code that's always been wrong starts to fail when it moves to an ARM server.

The compiler can still break it on x86-64. That's why you write for the C++ model, and not for the CPU.

## Happens-before

C++ hides all of this behind one relation. An operation A **happens before** B if:

- A comes before B in the same thread (**sequenced before**), or
- A **synchronises with** B, in another thread, or
- there's a chain of these from A to B.

These pairs synchronise:

| First | Then |
|---|---|
| Unlocking a mutex | The next lock of the same mutex |
| A release store | An acquire load that reads its value |
| Starting a thread | The first line of that thread |
| The last line of a thread | The return of `join` on it |
| `promise.set_value` | The return of `future.get` |

If a write happens before a read, and no other write comes between them, the read sees it. If two accesses conflict, one is non-atomic, and neither happens before the other, it's a data race.

So a correctness argument is a chain of arrows:

```
thread 1                        thread 2
price = 101
   | sequenced before
ready.store(1, release) ------> ready.load(acquire) == 1
           synchronises with       | sequenced before
                                use(price)      sees 101
```

If you can draw the chain, it's correct. If there's a gap, it isn't, whatever your tests say.

Happens-before is **not about time**. A store that ran a millisecond earlier by the clock doesn't happen before your load unless a chain connects them.

## Sequential consistency

**Sequential consistency** is what most people expect: all operations appear in one single order, and each thread's own operations keep their order within it. C++ gives you this if the program has no data races and every atomic uses the default order, `seq_cst`.

It rules out the double zero above. Release and acquire don't, because they order a thread's *earlier* work before the store, and its *later* work after the load. They say nothing about a store followed by a load.

On x86-64, the fix costs one full barrier for each `seq_cst` store. GCC emits `xchg`, which waits for the store buffer to drain.

## Atomic doesn't mean ordered

Keep three properties apart:

- **Atomicity**: nobody sees the operation half done.
- **Visibility**: other threads see it eventually. Coherence provides this.
- **Ordering**: what else they're guaranteed to see with it.

A relaxed atomic gives the first two. Release, acquire and `seq_cst` add the third. `volatile` promises none of them between threads.

## Common mistakes

- **"The other core has a stale cache."** Coherence prevents that. The value is in a store buffer or a register, or the operations were reordered.
- **Thinking that a barrier "flushes the cache".** It orders this core's accesses, and makes some wait for the store buffer.
- **Testing on x86-64 and calling it proven.** Its hardware hides three of the four reorderings. ThreadSanitizer checks happens-before instead, so it finds missing pairs anywhere.
- **Plain flags in double-checked locking.** The fast path needs an acquire load, or it can see the pointer before the object behind it.

## In an interview

A common question is: "Can both threads read 0?" Say yes, name the store buffer, then say that `seq_cst` prevents it and release-acquire doesn't. Another is: "What can x86 reorder?" The answer is only a store with a later load from another address.

A good sentence is: "I don't reason about caches. I look for a happens-before chain from the write to the read, and if I can't name the pair that connects the threads, it's a race."
