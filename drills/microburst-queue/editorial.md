One line is the whole model: `free_at = max(free_at, arrival) + size * time_per_byte`. The `max` is the difference between a busy port and an idle one. The same line describes a single-threaded program handling events, so this drill is also about your own code.

Integers avoid rounding trouble. In picoseconds, 10, 25 and 100 Gbit/s come to exactly 800, 320 and 80 ps per byte.

Put numbers on it. If ten sources each send one 1,500-byte frame to a 10 Gbit/s port at the same instant, the last one waits for the nine before it: 9 * 1.2 µs = 10.8 µs. That's many times the latency of the switch itself, and a graph of use per second would show almost nothing.

What to do about it: faster links for the busy port, separate ports for market data and for everything else, and capture that measures delays per packet rather than average load. Bigger buffers prevent loss, but the frames that would have been lost now arrive late instead.
