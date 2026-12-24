## Approach

- Each slot has an atomic holding the announced epoch, or a value that means idle.
- Each slot has a private list of retired objects. Each entry has the pointer, a function that knows its type, and the epoch when it was retired.
- `collect` scans the slots, moves the epoch on by one if everyone is up to date, then frees the front of its own list.

## Why two steps

Suppose an object is unlinked and retired while the epoch is `e`. Any reader that can hold it loaded the pointer before the unlink, so it announced `e` or something older.

- The step from `e` to `e + 1` can happen while that reader is active, because it announced `e` and is up to date. So `e + 1` proves nothing.
- The step from `e + 1` to `e + 2` needs every active slot to have announced `e + 1`. The reader hasn't, so it must have left.

At `e + 2`, everyone who could have held the object is gone. A reader that enters later can't find it, because it's already unlinked.

## Memory ordering

`enter` stores the announcement, and then the caller loads a pointer. `collect` loads the announcements after the updater has unlinked the object. Each side writes one thing and reads the other, which is the **store-buffering** pattern. Release and acquire allow both sides to read old values: the reader gets the old pointer, and the scan finds the slot idle. Making all four operations `seq_cst` rules that out.

`exit` only needs `release`. The scan that sees the slot idle acquires it, so the reader's last access happens before the `delete`, even when a different thread does the deleting.

ThreadSanitizer catches a relaxed `exit`. It doesn't catch a weak `enter`, so for that one you need the argument above.

## Complexity

`enter` and `exit` are constant time. `collect` looks at every slot, so real libraries call it only after every hundred or so retirements.

## Compared with the alternatives

| | Cost for a reader | A stalled reader |
|---|---|---|
| Epochs | two stores to its own line for each visit | stops **all** freeing, so memory grows without limit |
| Hazard pointers | a `seq_cst` store and a second load for each object | holds back only the objects it names |
| Reference counts | two atomic updates of a shared line for each object | holds back only the objects it uses |

## Follow-up questions

- **A thread is descheduled inside a read section. What happens?** The epoch advances at most once more, and nothing newer is freed until the thread runs again. Keep sections short, and never block inside one.
- **How does RCU in the kernel make readers even cheaper?** On a kernel without preemption, a read section only has to avoid sleeping. A context switch on every CPU then proves that all the old readers have finished.
- **Does this solve ABA too?** For pointers in a structure whose nodes are always retired this way, yes. A node's address can't be reused while a reader that saw it is still active.
- **How would you make it hard to misuse?** Return an RAII guard from `enter`, so that a thread can't forget to `exit`.
- **What if threads come and go?** Hand out slots from a lock-free list, and pass a departing thread's retired list to another thread.
