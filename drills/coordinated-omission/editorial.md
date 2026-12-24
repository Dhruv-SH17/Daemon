`from_schedule` is the real fix: decide when each request should be sent, and time it from then. A queue of late requests then shows up as latency, which is what a user would feel.

`backfill` is a repair for data you've already collected. It assumes that requests would have arrived steadily during the stall, so it's an estimate. The well-known HdrHistogram library offers the same correction.

Both are O(size of the output). Guard against an interval of 0 in `backfill`, or the loop never ends.

**Say it aloud:** "My load generator must not slow down when the server does, or it hides the very latencies I'm looking for."
