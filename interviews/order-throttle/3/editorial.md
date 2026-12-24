Only the latest price of an order matters, so there's never a reason to have two waiting messages for one order. A replace looks for the order in the map. If something is waiting, it changes the price there. If not, it joins the queue.

This is **conflation**, the same idea that market data feeds use for slow readers: when you can't keep up, skip what's out of date instead of falling further behind.

| What's waiting | `replace` | `cancel` |
|---|---|---|
| Nothing | Queue a replace | Queue a cancel |
| The new order | Change its price | Drop it, send nothing |
| A replace | Change its price | Drop it, and queue a cancel |

Drawing this table in the interview is the quickest way to find the case that most people miss, the last one: the replace isn't needed any more, but the exchange still has the order.

**Keep the place.** If each change moved an order to the back, an order whose price changes more often than the queue empties would never be sent.

**The message is still a new order.** A replace for an order that hasn't left must not turn it into a `Replace`, because the exchange would reject one for an order it's never seen.

**Follow-up: make it thread-safe.** The strategy and the gateway usually run on different threads. One mutex around everything works, since each operation is short. A lock-free queue doesn't fit well, because conflation has to change messages that are already in the queue.

**Follow-up: fewer allocations.** Give each order a slot in an array, with the links of the list inside it. Then nothing allocates once the array is as big as the most orders you ever have.
