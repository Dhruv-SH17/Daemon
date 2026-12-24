Keep the three cases in order: already there, room, full. Checking for a duplicate first means that a full leaf never splits for nothing.

`count_less` reads every key, even after it has passed the right place. For 8 to 16 keys that's usually as fast as a binary search or faster: the keys are in one or two cache lines, the loop has no unpredictable branch, and the compiler can use SIMD. Check `at < count` before you compare `keys[at]`, because the rest of the array is stale.

In a whole tree, the split passes `right` and its first key up to the parent, which inserts them in the same way and may split too.

**Say it aloud:** "A B-tree grows from the leaves up. A full node splits in half and hands a separator to its parent, so every leaf stays at the same depth."
