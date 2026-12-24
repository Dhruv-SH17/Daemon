The four bugs, in the order they appear:

1. **`reduce` wraps round.** If `by` is larger than the quantity, the unsigned subtraction gives a huge number instead of removing the order. Compare before you subtract.
2. **`replace` keeps its place after a quantity increase.** The price test alone isn't enough.
3. **`best` returns the highest ask.** The map is in ascending order, so the best ask is at the front.
4. **An empty level stays in the map.** `best` then reports a price with nothing there.

The fourth is the one to look for in any order book. Whenever an order can leave, ask who removes the level, and what that does to the best price.

**Say it aloud:** "I check the state after each path that removes an order: the id map, the queue, the level total and the best price."
