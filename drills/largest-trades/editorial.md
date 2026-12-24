A new trade matters only if it beats the **smallest** of the k you hold. So that's the one to keep at hand, which means a min-heap. Reaching for a max-heap because you want the largest is the usual mistake.

**Complexity:** O(log k) per trade in the worst case. Most trades in a random stream fail the first comparison, so they cost O(1).

If all the data is in memory, `std::nth_element` finds the k largest in O(n) on average, with no heap. The heap is for streams.
