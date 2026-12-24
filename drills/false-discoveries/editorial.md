Sort, compare with a rising line, and take the last value under it. That value is a cut-off for the original array, so there's no need to undo the sort. Equal p-values are always treated alike. The cost is O(m log m).

**Why does it work?** Suppose that you keep everything up to a cut-off `p`. If nearly all signals are useless, about `m * p` of them pass by luck. If `k` pass in total, the share that are false is about `m * p / k`. Asking for that to be at most `q` gives `p <= q * k / m`.

**Why the last one, and not the first failure?** The procedure looks for the largest set whose expected share of false signals is acceptable. A gap in the middle doesn't matter.

**Compared with Bonferroni:** Bonferroni keeps only p-values up to `q / m`, so that even one false signal is unlikely. That's right if a single mistake is expensive. Benjamini-Hochberg accepts some false signals in return for finding more real ones, which suits a first screen.

**Follow-up:** it's proved for independent tests, and for a common kind of positive correlation. For any other dependence, divide `q` by `1 + 1/2 + ... + 1/m` (Benjamini-Yekutieli).

**Say it aloud:** "Bonferroni controls the chance of any false signal. Benjamini-Hochberg controls the share of my picks that are false."
