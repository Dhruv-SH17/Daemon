Sort, then walk through with one variable: the number that must come next. Old updates and duplicates are both "below `next`", so a single test covers them.

The off-by-one matters more here than usual. Applying update `N` again on top of a snapshot that includes it does no harm if the message sets a quantity. If it adds to a quantity, the book is wrong from then on.

A gap between the snapshot and the buffer means that the snapshot was taken too long ago. You keep buffering and wait for a newer one. You can't fix it by applying what you have.

**Say it aloud:** "I start buffering before I request the snapshot. If I did it the other way round, updates could fall between the two."
