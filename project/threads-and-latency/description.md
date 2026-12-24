## Prerequisites

- Queues for one producer and one consumer: [Lock-Free SPSC Queue](/problems/spsc-queue). This stage uses one, with a few changes
- Release and acquire: [Atomics and ordering](/learn/atomics-and-ordering)
- Percentiles, and how measurements go wrong: [Benchmarking](/learn/benchmarking) and the drill [Coordinated Omission](/drills/coordinated-omission)
- How to start and join a `std::thread`

## Task

This is stage 6 of 6. The system from stage 5 does everything on the thread that calls it. If that thread also reads the network, a slow decision delays the next read, and the kernel's buffer can overflow. So give the system its own thread, pass packets to it through a lock-free queue, and measure how long each one takes.

```
network thread                    the pipeline's thread
publish(packet) -> [ queue ] -> system.on_packet -> record the latency
                                system.on_timer when there's nothing to do
```

`types.hpp` is given, and the tests also use `trading_system.hpp` and the files before it. `now_ns` is in the starter code, so keep it as it is. Write two classes.

```cpp
class LatencyHistogram {
public:
    void record(std::uint64_t ns);
    std::uint64_t count() const;
    std::uint64_t max() const;                 // 0 if nothing was recorded
    std::uint64_t percentile(double p) const;  // p is from 0 to 100
};

template <class System, std::size_t Capacity = 1024>
class Pipeline {
public:
    explicit Pipeline(System& system);
    ~Pipeline();
    void start();
    void stop();
    bool publish(std::span<const std::byte> packet, std::uint64_t received);
    const LatencyHistogram& latency() const;
};
```

## Requirements

**LatencyHistogram**

Keeping every value would use too much memory, so count them in buckets.

- `record` accepts any 64-bit value. It takes constant time and never allocates. The whole object is no larger than 16 KB.
- The **exact** percentile `p` of `n` values is the one at position `p / 100 * n`, rounded up, when they're sorted and counted from 1. For `p` = 0, it's the smallest.
- `percentile` returns a result `r` where `exact <= r <= exact + exact / 16`, using integer division. So values below 16 are exact. `r` is also never above `max()`. With no values, it's 0.
- The tests avoid positions where floating-point rounding could decide the answer.

**Pipeline**

- `start` begins a thread that handles packets. Each packet is passed to `system.on_packet(bytes, now)`, in the order they were published, where `now` is a `now_ns()` taken just before the call.
- Whenever the queue is empty, that thread calls `system.on_timer(now)` over and over, also with the current time. It doesn't sleep.
- Between `start` and `stop`, only the pipeline's thread uses `system`.
- `publish` copies the packet, so the caller may reuse its buffer. `received` is when the packet arrived, from `now_ns()`.
- `publish` returns `false`, and changes nothing, if the packet is larger than `kMaxPacket`, or if `Capacity` packets are already in the queue. It never waits. A packet stays in the queue until `on_packet` has returned for it. An empty packet is allowed.
- `publish` also works while the pipeline is stopped, including before the first `start`. Those packets are handled after the next `start`.
- For each packet, record the time from `received` until `on_packet` has returned.
- `stop` lets the thread handle every packet that was published before it, waits for the thread to end, and returns. After that, `system` isn't called again until the next `start`.
- `start` does nothing if the pipeline is running, and `stop` does nothing if it isn't. After `stop`, `start` works again, and the histogram carries on from where it was.
- The destructor calls `stop`.

## Constraints

- `Capacity` is a power of two, and at least 1.
- One thread calls `publish`. `start` and `stop` are never called at the same time as each other or as `publish`.
- `latency` is only read while the pipeline is stopped.
- Mutexes, condition variables and semaphores aren't allowed. Use `std::atomic`.
- `publish` never allocates.
- Data that the two threads write often should be on separate cache lines. The tests can't check this.

## Example

```cpp
Pipeline<TradingSystem<Gateway>> p(system);
p.start();
p.publish(packet, now_ns());  // true
p.stop();                     // the packet has been handled
p.latency().count();          // 1
p.latency().percentile(99);   // the time that packet took, in nanoseconds
```

## Why this matters

Reading the network on one core and deciding on another is a common design, because each loop stays short and its data stays in its own cache. Explaining the handover is a standard interview question, right down to which store pairs with which load.

Latency is judged by its tail. A median of 1 microsecond is little use if the slowest 1% take 500, because the busiest moments are often when speed matters most. Measuring from arrival, not from when you got round to the packet, is what makes the queueing visible.

Your computer's numbers will be noisy: other programs, power saving and virtual machines all interrupt your threads. Real systems pin threads to isolated cores for that reason.
