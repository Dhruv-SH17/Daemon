Two atomics, one for the quantity and one for "cancelled", always leave a gap. A fill can check the flag, then the cancel runs, and then the fill takes shares that have already been cancelled. Putting both facts in **one** word closes the gap, because `compare_exchange` checks and changes them together.

Here one special value is enough: 0 means filled, the top bit alone means cancelled, and any other value is the live quantity.

The loop is the same for both operations: load, decide, attempt, and **decide again** if the attempt fails. The amount to take must be worked out again too, since another fill may have left less.

`relaxed` is correct because the order's own state is the only thing passed between threads. If the winning thread then handed over other data, such as a cancel message, that hand-over would need release and acquire.

**Say it aloud:** "If two facts must change together, I pack them into one atomic word, so a single compare-exchange covers both."
