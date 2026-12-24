## Task

Write a guard that pins the calling thread to one CPU for as long as the guard lives.

```cpp
class PinnedScope {
public:
    explicit PinnedScope(int cpu);  // throws std::system_error on failure
    ~PinnedScope();
    PinnedScope(const PinnedScope&) = delete;
    PinnedScope& operator=(const PinnedScope&) = delete;
};
```

## Requirements

- While the guard lives, the calling thread may run only on `cpu`. Other threads aren't affected.
- The destructor restores exactly the mask that the thread had before. Guards may be nested. A guard is destroyed by the thread that made it.
- If `cpu` can't be used, throw `std::system_error` and leave the thread's mask as it was. That includes negative numbers and numbers of `CPU_SETSIZE` or more.

## Example

```cpp
{
    PinnedScope pin(3);
    sched_getcpu();   // always 3 here
}
// the thread may run on its old set of CPUs again
```
