## Prerequisites

- Percentiles, and how a benchmark can mislead: [Benchmarking](/learn/benchmarking)
- What an allocation costs, and why the cost varies: [Allocators](/learn/allocators)
- Tools for finding where the time goes: [Profilers and counters](/learn/profilers-and-counters)

## Task

`Gateway` checks an order, encodes it and writes it to the exchange. An event loop on one thread calls `send` and `cancel`, and calls `on_idle` whenever there's nothing else to do. `run_load_test` replays recorded orders and reports the latency.

The load test says that the 99th percentile (p99) is under 2 microseconds. The desk sees something else:

> At the open, one or two orders in a hundred reach the exchange hundreds of microseconds late, and a few take more than 5 ms. The orders just after a slow one are late too. Timestamps from the network card agree with us, not with your load test.

Find out why some orders are slow, and why the load test doesn't show it. Fix both.

## Requirements

**Gateway**

- Once it's warmed up, `send` and `cancel` never allocate memory, whatever the symbol and whatever the result.
- `send` and `cancel` don't write to the log's sink, unless there are thousands of lines waiting. The tests allow for 1,000 lines between calls to `on_idle`.
- No log line is lost or changed, and they stay in order. After `on_idle`, or once the gateway is destroyed, everything has been written.
- Messages, results, the throttle and the ids stay as they are.

**Load test**

- `orders` counts every order.
- An order's latency is the time from when it was due until `send` has returned. If it was late because of the orders before it, that counts.

Keep the public functions of `Gateway`, `Histogram` and `run_load_test`. The rest is yours to change.

## Example

```cpp
gateway.add_instrument("ESZ6", 100, 25);
gateway.send("ESZ6", Side::buy, 5, 500'025);  // writes "35=D|11=1024|55=ESZ6|54=1|38=5|44=500025"
gateway.on_idle();                            // now "1000 new 1024 ESZ6 buy 5 at 500025: sent" is in the log
```

Suppose that orders are due every 10 microseconds, and one of 10,000 takes 20 ms. The 2,000 orders behind it wait too, so the p99 is about 19 ms.

## Why this matters

The orders that matter most come when the market is busy, and that's when the slow 1% appears. Finding it takes two skills that interviewers ask about: knowing what can block on a critical path, and not believing a measurement until you know what it leaves out.
