Keep the first `k` items. When item number `n` arrives, draw `j = below(n)`. If `j < k`, it replaces the item in place `j`.

**Why it's fair.** The new item is kept with probability `k/n`, as it should be. An older item was in the sample with probability `k/(n - 1)`, and is thrown out only if `j` is exactly its place, with probability `1/n`. So it survives with probability `k/(n - 1) × (n - 1)/n = k/n`. By induction, the rule holds for every `n`.

The usual slip is counting the new item after the draw, so that `below` gets `n - 1`. Then the item number `k + 1` is always kept.

**Follow-ups.** For very long streams, you can draw how many items to skip instead of drawing for each one. To merge samples from two machines, choose from each in proportion to how many items it saw.

**Say it aloud:** "The nth item gets in with probability k over n, and everyone already inside survives with exactly the chance that keeps them at k over n too."
