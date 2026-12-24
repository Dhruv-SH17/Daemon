## Approach

Contracts linked by quotes form groups. Within a group every difference is known, and between groups none is. Quotes only ever merge groups, so union-find fits.

The addition is an offset for each contract: `price(x) - price(parent)`. Adding up offsets on the way to the root gives `price(x) - price(root)`. For two contracts with the same root, the root's price cancels:

`price(a) - price(b) = da - db`

To merge two groups, attach one **root** to the other, with an offset that makes the new quote true. Write it out instead of guessing the sign:

- price(a) = price(ra) + da
- price(b) = price(rb) + db
- price(a) - price(b) = diff, so price(rb) - price(ra) = da - db - diff

If `rb` has the larger group, `ra` goes under it instead, with the negative of that offset.

If the two already share a root, the quote either agrees with the known difference or contradicts it. Nothing needs storing.

## Details that catch people out

- **Attaching a to b instead of root to root.** That tears `a` away from its group.
- **Signs.** Choose one meaning for the offset, write it beside the field, and derive the rest.
- **Path compression.** It's optional here. With union by size, paths have at most 17 steps for 200,000 contracts. If you add it, each contract's offset must become its total to the root at the same time. That's the classic bug in this structure.

## Complexity

O(log n) per call with union by size alone, and O(α(n)) amortised with path compression as well. α is the inverse Ackermann function, which is below 5 for any practical n.

A graph search per query is also correct, but costs O(n) each time.

## Follow-up questions

- How do you handle exchange rates? Store ratios and multiply. Exact comparison no longer works with floating point, so you need a tolerance, or the logs of the rates.
- What if each quote is a range, such as a bid and an ask? Then each is an inequality, and union-find isn't enough. Difference constraints are solved with shortest paths, where a negative cycle means a contradiction.
- How do you remove a quote? Union-find can't. With all the operations known in advance, process them offline with a version that can undo its last step, which means no path compression.
