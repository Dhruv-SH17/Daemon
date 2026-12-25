Removing a node from a lock-free list takes one instruction. Knowing when you can free it is the hard part. "And what about the memory?" is the standard follow-up to every lock-free question, so it's worth having a complete answer ready.

You need [Lock-free and wait-free](/learn/lock-free-and-wait-free) first, especially the Treiber stack.

## The broken pop

```cpp
Node* pop() {
    Node* old = head.load(std::memory_order_acquire);
    while (old && !head.compare_exchange_weak(old, old->next)) {}
    return old;                 // and then the caller deletes it?
}
```

This has two separate bugs.

1. **Use after free.** Between loading `old` and reading `old->next`, another thread can pop that node and delete it.
2. **ABA.** Even if nodes are never freed, only reused, the compare-and-swap (CAS) can succeed when it shouldn't.

## ABA, step by step

The stack is A, B, C. Thread 1 starts a pop and is then paused.

```
head -> A -> B -> C

T1: old = A, next = B           (paused before its CAS)
T2: pops A                      head -> B -> C
T2: pops B, and keeps it        head -> C
T2: pushes A back               head -> A -> C
T1: CAS(head, A, B) succeeds    head -> B        <- B belongs to T2!
```

The CAS asked "is the head still A?" The answer was yes. What it needed to know was "has anything changed?" The value went from A to B and back to A, which gives the problem its name. B is in the stack while T2 is using it, and as soon as T2 changes `B->next`, C is lost.

It doesn't take bad luck. A pool or `malloc` tends to hand back the block that was freed most recently, so the same address comes round again quickly.

## Fix 1: a version

Keep a counter beside the pointer, change both in one CAS, and add 1 on every change. "A, version 7" and "A, version 9" are different.

| Layout | Version bits | Notes |
|---|---|---|
| 48-bit pointer and version, in 64 bits | 16 | Relies on x86-64 user addresses fitting in 48 bits |
| 32-bit pool index and version, in 64 bits | 32 | Portable, and suits a fixed pool |
| 64-bit pointer and version, in 128 bits | 64 | Needs `cmpxchg16b`, which is slower |

A version can wrap. To be fooled, a thread has to sleep through exactly 65,536 changes with 16 bits, or a multiple of it. With 32 bits that's about 4 billion.

**A version fixes ABA only.** The paused thread still reads `old->next`, so the node must still be readable memory. If nodes live in a pool that's never freed, that's fine, and it's the simplest good answer for a trading system.

Architectures with load-linked and store-conditional instructions, such as ARM, can detect any write to the line, not just a changed value. But C++ gives you only CAS, so you can't rely on it.

## Fix 2: delay the free

The alternative is to **retire** a removed node: put it on a list, and free it once no thread can still hold a pointer to it. This is **safe memory reclamation**. It fixes both bugs in one go. A node's address can't come round again while somebody still remembers it. There are three main ways to know when it's safe.

### Hazard pointers

Each thread has a slot where it announces the node it's about to use.

```cpp
do {
    p = head.load();
    hazard[me].store(p);        // announce
} while (p != head.load());     // check again: is it still the head?
// p can't be freed until hazard[me] changes
```

To free a retired node, scan every slot and keep any node that's named in one.

The second load is essential. The node may have been retired and freed between the first load and the announcement. If the head hasn't changed since the announcement, the announcement came in time. "Announce, then load" is a store followed by a load, so it needs `seq_cst`. See [The memory model](/learn/memory-model).

### Epochs

A global counter, the **epoch**, moves on only when every active reader has announced the current value.

- A reader announces the epoch when it starts, and says when it's done.
- A node retired in epoch `e` is freed once the epoch reaches `e + 2`.

Why two? A reader that's still inside epoch `e` allows the step to `e + 1`, because it's up to date at that moment. The step to `e + 2` needs everybody to have announced `e + 1`, so that reader must have left. You build this in [Epoch-Based Reclamation](/problems/epoch-reclamation).

### RCU

**Read-copy-update** (RCU) is the same idea, taken furthest in the Linux kernel. A writer copies the data, changes the copy, swings the pointer to it, and waits for a **grace period**: the time until every reader that might have seen the old version has finished. Then it frees the old one.

On a kernel without preemption, entering a read section costs no atomic operation and no barrier. The kernel just knows that a CPU that has switched context isn't in one any more. This makes RCU ideal for data that's read constantly and rarely changed, such as routing tables.

### Reference counts

A `shared_ptr` frees its object when the last user leaves. It's easy to get right, but every reader writes to one shared counter, so it doesn't scale across cores.

## Choosing

| | Reader cost | If a reader stalls | Good for |
|---|---|---|---|
| Fixed pool with versions | none | nothing happens | Trading systems, known sizes |
| Hazard pointers | a `seq_cst` store for each node | a few nodes wait | Bounded memory |
| Epochs | one store on the way in and out | **all** freeing stops | Long walks through many nodes |
| RCU | almost nothing | writers wait, memory grows | Read-mostly data |
| Reference counts | two atomic updates | its own object waits | Simplicity |

C++26 adds hazard pointers and RCU to the standard library. Until then, people use a library such as Folly or liburcu.

You can also **avoid the problem**. A ring buffer never frees its slots. A consumer that takes a whole list with one `exchange` owns every node in it.

## Common mistakes

- **"I use a version, so I can delete nodes."** The version protects the CAS, not the read of `old->next`.
- **Leaving out the second check with a hazard pointer.** It works for weeks, then crashes.
- **Freeing after one epoch.** A reader from the epoch before can still be there.
- **Blocking inside an epoch or RCU read section.** Nothing can be freed until you come back.
- **Thinking that ABA needs a pointer.** Any CAS on a value that can return has it, such as a state that goes from Idle to Busy to Idle.

## In an interview

Expect to draw the ABA interleaving. Practise until you can do it in a minute, with the three-node stack above. Then say how you'd fix it, and add before you're asked that the version doesn't make it safe to free memory.

A good sentence is: "There are two problems here. A version counter solves ABA, and I still need safe reclamation, so I'd take the nodes from a fixed pool, or use hazard pointers or epochs if the size isn't bounded."
