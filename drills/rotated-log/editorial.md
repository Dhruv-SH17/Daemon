There is only one drop, so when you cut the range in two, at least one half is in order. Compare the ends to find which. In that half, a simple range check says whether `seq` could be there. If it couldn't, search the other half.

The comparison `at(lo) <= at(mid)` needs the `=`. With two elements left, `lo == mid`, and that one-element half is in order.

The other approach is two searches: first find the drop, which is a "first true" search for `dump[i] < dump[0]`, then search the correct side normally. It's a little longer but easier to get right. Say which one you're choosing and why.

**Complexity:** O(log n). It depends on the values being different. With repeats, `at(lo) == at(mid) == at(hi)` tells you nothing, and the worst case becomes O(n).
