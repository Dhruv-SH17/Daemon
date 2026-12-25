Filter, then transform, then take. With `take` first, you'd look at only the first `n` trades of any kind.

The lambda in `filter` must capture **by value**. The view is just a description of the work, and the lambda runs later, when the caller loops. By then, `symbol` and `min_size` have been destroyed. Copying a `string_view` is cheap, and it refers to characters that the caller keeps alive.

Nothing is read after the last match: `take` stops the loop as soon as it has `n` items.

**Say it aloud:** "A view runs later, so everything it refers to has to live longer than it does."
