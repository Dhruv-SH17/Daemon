Refill lazily: on each call, add the tokens that have arrived since the last one, cap at `burst`, then try to spend. That's O(1), with no timer and no list of past messages.

Count in units of a billionth of a token. Then `rate` tokens a second is `rate` units per nanosecond, and the arithmetic is exact. The common bug is `tokens += elapsed * rate / 1e9` in whole tokens with `last = now`. A caller who retries every microsecond throws away the remainder each time, and never gets another token.

The other trap is overflow. After a long gap, `elapsed * rate` can exceed 64 bits. Compare `elapsed` with the time needed to fill the bucket **before** multiplying.

A token bucket can let through up to `burst + rate` messages in one second. If the venue counts messages in a strict sliding window, keep the send times of the last N messages in a ring buffer instead.

**Say it aloud:** "I store the remainder as well as the tokens, so the average rate is exact however often I'm called."
