## Task

A **reader-writer lock** lets many readers in together, or one writer alone. Write a simple one.

```cpp
class RwLock {
public:
    void lock();            // waits until nobody is inside, then enters as the writer
    void unlock();
    void lock_shared();     // waits until no writer is inside, then enters as a reader
    void unlock_shared();
};
```

## Requirements

- While a writer is inside, nobody else is. Any number of readers can be inside together.
- A reader waits only for a writer that is **inside**. Waiting writers don't hold readers back.
- When the lock becomes free, waiting threads are woken. Nobody sleeps while they could go in.
- A thread sees everything that earlier writers wrote.
- It works with `std::unique_lock` and `std::shared_lock`.
- Waiting threads sleep.

Threads release exactly what they locked, and never lock twice.

## Example

```cpp
RwLock lock;
{
    std::shared_lock a(lock);   // reader
    // other readers can be in here too
}
{
    std::unique_lock w(lock);   // writer, alone
}
```
