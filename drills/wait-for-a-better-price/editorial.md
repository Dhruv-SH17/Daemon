Keep a stack of ticks that are still waiting. Their prices never increase from bottom to top: if a later one had been higher, it would have answered the ones below it. So a new price only has to look at the top, and it pops everything it beats.

Store **indices**, not prices. You can get the price from the index, but not the other way round.

**Complexity:** O(n). Each index is pushed once and popped at most once.

**Say it aloud:** "The stack holds the elements still waiting for an answer, and it's sorted, so I only compare with the top."
