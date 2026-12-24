You can't compute the rate directly, but you can **check** one easily. And the check is monotonic: if a rate is fast enough, so is every higher one. That's all a binary search needs. The array it searches is the imaginary list of answers: false, false, true, true.

The bounds are 1 and the largest queue. At that rate every queue takes one tick, and there are at least as many ticks as queues.

**Complexity:** O(n log M), for n queues with at most M messages each. With M = 10^12, that's about 40 passes.

**Say it aloud:** "The answer is a number in a known range, feasibility is monotonic, and I can check one candidate in O(n). So I'll binary search on the answer."
