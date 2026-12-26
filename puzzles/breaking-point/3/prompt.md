We sent your answer to a customer, and it was wildly wrong. Your code did what it should. The rig didn't: a sensor sticks now and then, and it reports a break that didn't happen, or misses one that did.

We can't fix the sensor, but we know how bad it is. In one run, no more than `wrong` of its results are false.

```cpp
std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load, int wrong);
```

**I still need the exact answer, every time.** And no, we can't afford to run every try over and over. Ask me what we can afford.
