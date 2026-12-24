**The reserve trap.** `reserve(n)` in libstdc++ allocates exactly `n`. Calling it before every batch replaces geometric growth with a reallocation each time, so appending n ticks costs O(n²). Call `reserve` once with the final size, or not at all.

**The aliasing trap.** When the vector reallocates, every pointer, reference, iterator and span into it dies. That includes your own function's arguments. The fix is to copy the batch into the new array while the old one still exists. `push_back(v[0])` works for the same reason: the library takes care of it.

`history.insert(history.end(), batch.begin(), batch.end())` grows correctly, and is what you'd normally write. But the standard forbids passing iterators into the vector itself, so it isn't allowed for the self-append case.

**Say it aloud:** "Any operation that can grow a vector may invalidate everything that points into it, including my parameters."
