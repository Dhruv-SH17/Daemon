Work in passes. Try to remove each block of half the list, then a quarter, and so on down to single items. When one item is to blame, each pass discards about half of what's left, so the total is roughly two calls for each halving. This is a simple form of **delta debugging**.

The end needs care. One pass over single items isn't enough, because `fails` can be any function: an item that was needed at the start of the pass may not be needed once a later one has gone. Repeat until a whole pass removes nothing. That pass is also the proof that the result is minimal.

In the worst case, each pass over n items removes only one, so it takes O(n²) calls.

Libraries such as Hypothesis, RapidCheck and libFuzzer do this for you, and shrink the values as well as the list.

**Say it aloud:** "Random testing finds the bug, and shrinking makes it readable. Then I keep the small case as an ordinary regression test."
