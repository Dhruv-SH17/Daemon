## Task

A **counting semaphore** holds a number of permits. Taking one waits until there is one. Write it from a mutex and a condition variable.

```cpp
class Semaphore {
public:
    explicit Semaphore(int permits);
    void acquire();                                      // waits for a permit, then takes it
    bool try_acquire();                                  // never waits for a permit
    bool try_acquire_for(std::chrono::milliseconds t);   // gives up after t
    void release(int n = 1);                             // adds n permits
};
```

## Requirements

- The number of permits never goes below zero.
- After `release(n)`, up to `n` waiting threads continue.
- `try_acquire` returns `true` whenever a permit is available.
- `try_acquire_for` returns `true` as soon as it gets a permit, and `false` once the time has passed without one.
- Any thread may call `release`, even one that never acquired. There's no upper limit on permits.
- Waiting threads sleep.

`permits` is at least 0 and `n` is at least 1. Don't use the standard library's semaphores.

## Example

```cpp
Semaphore s(1);
s.acquire();        // takes the only permit
s.try_acquire();    // false
s.release(2);
s.try_acquire();    // true
s.try_acquire();    // true
s.try_acquire();    // false
```
