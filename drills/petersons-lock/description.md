## Task

Write a lock for exactly **two threads**, numbered 0 and 1, using only atomic **loads and stores**.

```cpp
class PetersonLock {
public:
    void lock(int me);     // me is 0 or 1
    void unlock(int me);
};
```

In Peterson's algorithm, a thread raises its own flag, then gives the turn to the other. It waits while the other's flag is up **and** it's the other's turn.

## Requirements

- Only one thread holds the lock at a time, and each thread sees what the other wrote while holding it.
- A thread that finds the lock free takes it without waiting.
- If both want it, neither waits for ever.
- No read-modify-write operations, fences, mutexes or semaphores.
- Choose memory orders that make it correct. Waiting threads may spin, and should yield.

## Example

```cpp
PetersonLock lock;
long total = 0;
// Thread me, where me is 0 or 1:
for (int i = 0; i < 1000; ++i) {
    lock.lock(me);
    ++total;
    lock.unlock(me);
}
// total == 2000 at the end
```
