Trying every assignment costs n!. But once the first k orders are placed, the rest only care **which** venues are taken, not who took them. So there are only 2^n different situations, one per subset.

Write a subset as the bits of an integer. `best[used]` is the lowest cost of filling exactly those venues. The number of set bits says how many orders are placed, so it also says which is next. Going through the subsets in increasing order is safe, because adding a bit always makes the number larger.

**Complexity:** O(2^n x n) time and O(2^n) memory. For n = 16 that's about a million steps, against 2 x 10^13 for every permutation.

**Recognising it:** n up to about 20, together with "assign", "visit all" or "each exactly once", suggests a bitmask. For much larger n, this particular problem has a polynomial solution, the Hungarian algorithm, in O(n^3). It's worth naming, not writing.
