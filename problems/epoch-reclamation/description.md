## Prerequisites

**What you should already know**

- What a Treiber stack or another pointer-based lock-free structure looks like
- Release-acquire ordering, and when `seq_cst` is needed
- Why a thread can't simply `delete` a node that it has removed: another thread may have loaded a pointer to it a moment earlier

**What to study first**

- [Read-copy-update](https://en.wikipedia.org/wiki/Read-copy-update), which has the same idea of waiting for old readers
- In Daemon: the lesson [ABA and memory reclamation](/learn/aba-and-reclamation) and its drill, Hazard Pointer, then problem 34, Lock-Free Stack Without ABA

## Task

Write an `EpochDomain`, which decides when memory that was removed from a lock-free structure can be deleted. Each thread that takes part has its own **slot**.

```cpp
class EpochDomain {
public:
    explicit EpochDomain(std::size_t slots);
    ~EpochDomain();                              // deletes everything still waiting

    void enter(std::size_t slot);                // from now on, this thread may hold pointers
    void exit(std::size_t slot);                 // it no longer holds any

    template <class T>
    void retire(std::size_t slot, T* object);    // already unlinked: delete it when safe
    std::size_t collect(std::size_t slot);       // returns how many objects it deleted

    std::size_t pending(std::size_t slot) const; // retired through this slot, not yet deleted
    std::uint64_t epoch() const;                 // the global epoch, which starts at 0
};
```

## How it works

There's one global **epoch**, a counter. A reader announces the epoch that it sees when it enters. The counter can only move on once every active reader has caught up with it. So after enough steps, every reader that was active when an object was removed must have left.

## Requirements

- `enter` announces the current global epoch in the slot. `exit` marks the slot idle. Between the two, the thread is **active**.
- `collect(slot)` does two things, in this order:
  1. It tries **once** to add 1 to the global epoch. That's allowed only if every active slot, including its own, has announced the current epoch. Idle slots don't matter.
  2. It deletes the objects retired through **this slot** that are now safe, and returns how many. An object retired when the global epoch was `e` is safe once the global epoch is at least `e + 2`.
- `retire` never deletes anything itself. It accepts objects of different types through one domain, and deletes each with its own type's `delete`.
- No function waits for another thread. `enter` and `exit` take constant time.
- Use no locks, `shared_ptr` or fences.

## Constraints

- Slots are numbered from 0 to `slots - 1`. Each is used by one thread at a time, and only that thread passes its number to any function.
- `enter` and `exit` come in pairs and aren't nested. `retire` and `collect` may be called while active or idle.
- `retire` is called after the object has been unlinked, so that no thread that enters later can reach it. Objects aren't null.
- **Callers load shared pointers, and unlink objects, with `seq_cst` operations.** You can rely on that in your reasoning.
- Destructors of retired objects don't use the domain.
- No thread is active when the domain is destroyed.

## Example

```cpp
EpochDomain domain(2);           // epoch 0
domain.enter(0);                 // slot 0 announces epoch 0
domain.retire(1, new Node);      // retired in epoch 0
domain.collect(1);               // 0 deleted. The epoch is now 1
domain.collect(1);               // 0 deleted. Slot 0 still says 0, so the epoch stays at 1
domain.exit(0);
domain.collect(1);               // 1 deleted. The epoch is now 2
```

## Why this matters

Removing a node from a lock-free structure is the easy part. Knowing when it can be freed is the hard part, and "what about the memory?" is the standard follow-up to any lock-free stack, queue or list.

Epochs are the usual answer when reads must be cheap: a reader writes to its own cache line twice, however many nodes it visits. RCU in the Linux kernel is built on the same idea. You should be able to explain why two steps are needed, and what goes wrong when one reader stalls.
