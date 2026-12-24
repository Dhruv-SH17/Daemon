Split a value into a range (its highest bit) and a position within it (the next 5 bits). For values of 32 or more, `shift = bit_width(v) - 6` brings the value to between 32 and 63. That gives 60 groups of 32 buckets, or 1,920 counters: 15 KB for the whole 64-bit range.

A bucket's width is at most 1/32 of the values in it, so the error is about 3% at worst. More bits per range give more accuracy for more memory. This is the idea behind the HdrHistogram library.

Because the buckets are the same in every histogram, `merge` is a simple addition. That's how you combine per-thread or per-minute results correctly. You can't average percentiles.

**Say it aloud:** "Recording is a shift, a subtraction and an increment, so it's cheap enough for the hot path."
