We have a hundred machines now, and each keeps its own counter. The person looking at the wall doesn't care which machine an event was on. They want **one number for all of them**.

Every so often, each machine sends us its counter. Build a single one from them:

```cpp
static EventCounter merge(std::span<const EventCounter> machines);
```

It goes in the class, and what comes back is an ordinary `EventCounter`: ask it for a count, and it answers for all the machines together. It has to fit in the **same eight kilobytes**.

I don't expect it to be quite as accurate as each one was, but I'll need to know how far out it can be. Everything else stays as it is.
