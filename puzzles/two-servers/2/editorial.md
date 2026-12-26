The last summary can't help here. It was built to lose what the ids were, and keep only enough to notice a change.

**Look at what cancels.** The two servers share millions of ids. You don't know them, and you don't need to: combine both summaries so that everything shared disappears. XOR does that. If you XOR the **raw** ids on each side, and then XOR the two results, each shared id appears twice and vanishes. What's left is the missing id, all 64 bits of it.

Notice that this is the same raw XOR that failed in part 1. It was bad at telling sets apart, because it isn't random. But that's exactly why it can give an id back.

**Which side?** XOR has no direction. Keep a count as well. If this server's count is one higher, the id is only here.

**Was it really only one?** Suppose this server has two ids that the other lacks, and the other has one that this lacks. The counts differ by 1, and the XOR of those three ids looks like a perfectly good id. You'd send somebody to look for a trade that doesn't exist.

You need a second opinion on your candidate, and part 1 supplies it. If the only difference is `id`, then the scrambled totals must differ by exactly `mix(id)`. For any other set of differences, that happens about once in 2^64.

```cpp
const std::uint64_t id = ids_ ^ other.ids_;
if ((extra != 1 && extra != -1) || (mixed_ ^ other.mixed_) != mix(id)) return std::nullopt;
```

So three numbers, 24 bytes, each doing one job: the count gives the side, the raw XOR gives the id, and the scrambled XOR says whether to believe it.

**The trap of 0.** Id 0 is allowed, and leaves the raw XOR unchanged. Decide whether the sets match by using all three numbers.

**Another way.** This particular `mix` can be reversed step by step. So a scrambled total and a count are enough: reverse the difference to get a candidate. But then nothing is left to check the candidate with, and you'd need a second total anyway.

**Follow-up: what about exactly two differences?** With sums of the ids and of their squares, you could solve for two unknowns, and with more powers, for more. It works if you do the arithmetic modulo a large prime, since totals that wrap at 2^64 lose information, but the algebra soon gets heavy. There's a simpler way to reuse what you have, and it may be what the interviewer asks next.
