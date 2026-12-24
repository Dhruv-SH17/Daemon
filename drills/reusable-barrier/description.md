## Task

A **barrier** holds threads until `n` of them have arrived, then lets them all go and closes again for the next round. Write one.

```cpp
class Barrier {
public:
    explicit Barrier(int n);
    bool arrive_and_wait();   // true for exactly one thread in each round
};
```

## Requirements

- No thread returns from `arrive_and_wait` until `n` threads have arrived in that round.
- It can be used again **at once**. A fast thread may arrive for the next round while slower ones are still waking up from this one.
- In each round, the last thread to arrive gets `true`, and the others get `false`.
- What each thread wrote before arriving is visible to all of them afterwards.
- Waiting threads sleep. Use a mutex and a condition variable, not the standard barrier, latch or semaphores.

`n` is at least 1. Exactly `n` threads use the barrier.

## Example

```cpp
Barrier step(4);
// Each of four threads:
for (int i = 0; i < steps; ++i) {
    simulate_my_part(i);
    if (step.arrive_and_wait()) print_progress(i);   // one thread prints
}
```
