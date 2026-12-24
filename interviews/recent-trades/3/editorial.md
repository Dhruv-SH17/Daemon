Each bucket holds what one slice of time contributes: two sums, a high and a low. A window of 60 buckets is 60 of those, 2.4 KB in one block, whether there are ten trades or ten million.

**The ring.** Bucket `n` lives at `n % buckets`. The slot remembers the bucket's number, and that does two jobs:

- `add` sees that the slot holds an older bucket, and starts it again.
- A query skips slots that are too old. After a quiet spell, the ring is full of buckets that nobody has overwritten, and they must not count.

Nothing runs when time passes, so there's no burst of clean-up work after a pause. The cost of every call is known in advance. That's often worth more than a lower average.

**What was given up.** The window used to cover exactly the last minute. Now it covers between 59 and 60 seconds, depending on where `now` falls in its bucket. More buckets make the step smaller, and the queries slower. Saying this unprompted is what the interviewer is waiting for: the requirement changed because you can't have an exact window, any number of trades and fixed memory all at once.

**Follow-up: make the queries faster.** Keep the totals of the closed buckets, and rebuild them when a new bucket starts. Queries then combine two things. It's only worth it if queries far outnumber buckets, and 60 buckets take tens of nanoseconds as it is.

**Follow-up: a percentile, such as the median trade size.** Sums and extremes from separate buckets can be combined, but medians can't. You'd keep a histogram in each bucket.
