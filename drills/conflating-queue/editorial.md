The queue holds symbols, not quotes. The quotes live in an array with one entry per symbol, so a newer one simply overwrites it. A flag records whether the symbol is already waiting.

Because each symbol waits at most once, the queue can never hold more than `symbols` entries. The size is bounded without dropping anything the consumer would want.

Keeping the symbol's place matters for fairness. If each update moved it to the back, a busy symbol could wait for ever.

Conflation suits quotes and depth levels, where only the latest state matters. Never conflate trades, order updates or anything else that adds up: each of those is a separate fact.

**Say it aloud:** "If the consumer falls behind, I conflate state and I queue events."
