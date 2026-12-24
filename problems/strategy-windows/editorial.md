## Approach

Sort the windows by end time. Consider the last one. Either it's skipped, and the answer is the best for the rest, or it's taken, and then only windows that end by `start - gap` can come before it. Because of the sort, those are a prefix.

`best[i + 1] = max(best[i], best[before(i)] + profit(i))`

Here `before(i)` is the length of that prefix, found by binary search. `best` never decreases, so it's enough to look at one prefix instead of every compatible window.

To recover the choice, walk back from `best[n]`. If `best[i] == best[i - 1]`, window i wasn't needed. Otherwise it was taken, so jump to its prefix.

## Why not greedy?

If every profit is the same, taking the window that ends first is optimal. That's the classic interval scheduling result, and it's worth knowing the proof idea: finishing earlier never leaves you with fewer options. Once profits differ, a short window worth 1 can block a long one worth 100, so greedy fails. Say this in an interview, since it shows that you considered it and know why it breaks.

## Details that catch people out

- **The boundary.** `end + gap <= start` allows windows that touch when the gap is 0. Using `<` loses profit.
- **Carrying indices.** The answer refers to the original order, so sort indices rather than the windows, or keep the index with each window.
- **Overflow.** `end + gap` is at most 2 x 10^18 here, which fits. With larger limits, compare `start - gap` instead, and check that too.

## Complexity

O(n log n) time for the sort and the n binary searches, and O(n) space.

## Follow-up questions

- What if k windows can run at once? Then it's a minimum-cost flow problem, or a dynamic programme over more state if k is small.
- What if you only need the number of windows, not a profit? Greedy by end time, in O(n log n).
- What if windows arrive one at a time, ordered by end time? The table extends by one entry per window, so each costs O(log n).
