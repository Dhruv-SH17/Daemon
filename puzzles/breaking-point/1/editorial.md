Write down what one try tells you. If the system copes with 500, it copes with everything below 500. If it breaks at 500, it breaks at everything above. Either way, half the range is settled, so try the middle.

The part that goes wrong is the end of the range. "It never breaks" is a possible result too, so there are `max_load + 1` results, not `max_load`. The neat way is to pretend that load `max_load + 1` always breaks. You never try it. You only allow the search to end there.

```
low = 1, high = max_load + 1
below low: fine.   from high up: breaks.
```

Each step keeps those two statements true, and the range shrinks every time. When `low == high`, that's the answer.

**Cost.** The number of tries is log2 of `max_load + 1`, rounded up. You can't do better in the worst case: k yes/no answers can only tell apart 2^k results.

**Say it aloud:** "Everything below `low` is fine and `high` breaks, and I'll keep that true at every step."

**Follow-up: what if a try that breaks the system costs much more than one that doesn't?** Then the middle is no longer the best place. You'd try lower loads, so that most tries come back fine. In the extreme case where you can only afford one breakage, you have to step up from the bottom.
