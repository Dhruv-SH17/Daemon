Cancels get a queue of their own, and `next` looks there first.

The more interesting case is a cancel for an order that hasn't left yet. Sending both would use two messages to achieve nothing, so the order is dropped. To find it, `place_` maps each waiting id to its position in a `std::list`, where removal is O(1) and doesn't disturb anything else.

**Without a list.** Lists allocate for each element and are unkind to the cache. The alternative is to keep a `deque`, mark dropped orders, and skip them in `next`. Two things then go wrong easily: `waiting` must not count the marked ones, and if the same id is pushed again, the old entry must stay dead while the new one lives. Storing a sequence number with each entry solves the second.

**Follow-up: can the gateway trust `false`?** Only if `cancel` and `next` run on one thread, or under one lock. If `next` has returned the order but the gateway hasn't written it to the socket yet, it counts as sent, and the cancel must follow it. The queue is right to say `true` there.

**Follow-up: should cancels have a limit of their own?** Many systems keep part of the limit in reserve for cancels, so that new orders can never use it all up.
