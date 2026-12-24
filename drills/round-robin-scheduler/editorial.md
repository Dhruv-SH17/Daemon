The queue, the clock and the next arrival are the whole state. The order of two lines decides the tie: admit the new arrivals, then put the pre-empted job back.

The quantum is a trade between latency and overhead. With `n` busy jobs, each waits about `(n - 1) * (quantum + switch_cost)` for its turn, and the share of time lost is `switch_cost / (quantum + switch_cost)`. A tiny quantum responds quickly and wastes the CPU. A huge one is just first come, first served.

The real cost of a switch isn't constant. The direct part is about a microsecond, and refilling the caches afterwards can cost far more.

**Say it aloud:** "A shorter time slice buys response time and pays for it in switches and cold caches."
