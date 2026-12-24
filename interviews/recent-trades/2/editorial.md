Sums can be undone, extremes can't. So keep every trade that might still become the highest, and drop the rest as early as possible.

A trade is finished as soon as a later one reaches the same price or higher, because the later one also stays in the window longer. Adding 5, 3, 4 leaves 5, 4. The 3 has gone, and if the 5 expires, the 4 is ready.

This gives a queue of falling prices for the high, and one of rising prices for the low. Each trade goes in once and comes out once.

**The usual mistake** is to keep only the best price so far. It's right until that trade expires, and then there's nothing to fall back on.

**The worst case** for memory is a price that only falls, which keeps every trade in the high's queue. That's no more than the queue that `vwap` already has, but it matters for what might be asked next.

This is [Rolling High and Low](/problems/sliding-window-max) inside a bigger class. In an interview, recognising the pattern is most of the work.
