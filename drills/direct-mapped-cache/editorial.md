Storing the whole line number is simpler than cutting out a tag, and just as correct: two lines in the same slot differ only in the tag bits anyway.

The `valid` flag matters. Without it, a zero-initialised cache claims to hold line 0 before anything has been loaded. Real caches keep the same bit.

The second example shows a **conflict miss**. The cache has four slots and the program uses two lines, but they fight over one slot. Adding ways fixes that, which is the next drill.
