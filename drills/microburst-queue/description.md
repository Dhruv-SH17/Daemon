## Task

Several fast links can feed one switch port at the same moment. Frames then queue in the port's buffer, and are dropped if it's full. This can happen within microseconds, on a link whose average use is 1%. It's called a **microburst**. Simulate it.

```cpp
struct Arrival {
    std::uint64_t time_ps;   // picoseconds
    std::uint32_t bytes;
};

struct PortResult {
    std::vector<std::optional<std::uint64_t>> departures;  // one for each arrival
    std::uint64_t peak_bytes = 0;
};

PortResult simulate_port(std::span<const Arrival> arrivals,
                         std::uint64_t ps_per_byte, std::uint64_t buffer_bytes);
```

## Requirements

- Arrivals are sorted by time. Those with equal times arrive in the order given.
- The port sends one frame at a time, first in, first out. A frame takes `bytes * ps_per_byte` to send. It can start as soon as it has arrived and the frame before it has completely left.
- `departures[i]` is the time at which the last byte of frame `i` leaves, or `nullopt` if it was dropped.
- A frame occupies its full size in the buffer from its arrival until its last byte has left. A frame that leaves at time `t` has freed its space for a frame that arrives at `t`.
- If a frame doesn't fit in the space left when it arrives, it's dropped. Later, smaller frames may still fit.
- `peak_bytes` is the highest number of bytes ever in the buffer.
- Don't loop over time. The cost must depend only on the number of frames.

## Example

At 10 Gbit/s, a byte takes 800 ps. The buffer holds 3000 bytes.

| Arrives (ps) | Bytes | Departs (ps) |
|---|---|---|
| 0 | 1500 | 1,200,000 |
| 100 | 1500 | 2,400,000 |
| 200 | 64 | dropped |
| 1,200,000 | 1000 | 3,200,000 |

`peak_bytes` is 3000.
