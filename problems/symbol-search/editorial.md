## Approach

Store the symbols in a trie. Each node stands for a prefix and keeps its answer: the three best symbols below it. A search walks down the prefix and copies the list.

A trade changes one symbol's total. That symbol appears under every prefix of its name, and nowhere else, so only the nodes on its own path need updating. That's at most 13 of them.

At each node, the symbol is either already in the top three or not. If not, it has to beat the third. Then move it up past anything it now beats.

## Why the update is so simple

Totals only grow. So the only symbol that can enter a list is the one that just traded, and nothing ever has to be found to replace a symbol that dropped out. If totals could shrink, a node might need its fourth-best symbol, which it doesn't store. You'd have to ask the children, or keep an ordered set in every node. Pointing out that this property makes the design work is the best thing you can say here.

## Details that catch people out

- **The same symbol twice.** Look for the symbol in the list before inserting it.
- **Storing volumes in the node.** A copy goes out of date. Store an ID, and keep the volume in one place.
- **References into a growing vector.** `nodes_.emplace_back()` can move every node. Index again after it.
- **Ties.** The order must be settled by name, not by which symbol arrived first.

## Complexity

O(length) for a trade and a search, with a constant of 3 for the list.

Memory is one node of 120 bytes per distinct prefix. That's wasteful when most nodes have one child. Alternatives are a sorted array of children, or a compressed trie that joins single-child chains.

## Alternatives

Because symbols are short, a **hash map from prefix to top three** does the same work with less code: update the entry for each prefix of the symbol. Lookups are one hash instead of a pointer chase per letter. It's a perfectly good answer, and accepted here.

A sorted list of symbols finds the matching range in O(log n), but must then look through the whole range. For a one-letter prefix, that's thousands of symbols.

## Follow-up questions

- What if volume should fade, so that recent trades count more? Scale new volumes up instead of old ones down. The totals still only grow, so the design survives, with an occasional rescale.
- What if the top 10 is wanted? Use the same method with a longer list. For a large k, keep a heap or an ordered set per node.
- How do you serve searches on another thread? Publish an immutable snapshot now and then. Suggestions can be slightly old.
