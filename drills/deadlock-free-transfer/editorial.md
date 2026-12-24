A deadlock needs a cycle: thread 1 holds A and wants B, while thread 2 holds B and wants A. If everyone takes locks in one **global order**, here by `id`, there can't be a cycle.

Three things to get right:

- **Every** function that takes two of these locks must follow the order, including the one that only reads.
- The same account passed twice must not be locked twice.
- Both locks are held for the whole transfer. Locking one account at a time can't deadlock, but `combined` could then run while the money is in neither account.

In real code, use `std::scoped_lock lock(from.mutex, to.mutex)`. It locks both with a deadlock-avoidance algorithm, and needs no order from you. It still mustn't be given the same mutex twice.

ThreadSanitizer reports two locks taken in opposite orders even when the run doesn't hang, which makes it a good way to find these bugs.

**Say it aloud:** "I break the circular wait condition by always locking the lower id first."
