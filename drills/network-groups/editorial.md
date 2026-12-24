This is **union-find**, or disjoint-set union. Each group is a tree, and its root names it. Two changes keep the trees flat:

- **Union by size:** hang the smaller tree under the larger. Then depth is at most log2(n).
- **Path halving:** while searching, point each node at its grandparent.

Either one gives O(log n) amortised. Together they give O(α(n)), where α is the inverse Ackermann function, which is below 5 for any real n.

Always take roots before changing anything. Linking `a` to `b` directly, instead of their roots, tears `a` away from the rest of its group.

It can't remove links. If you need that, process the operations backwards, or use another structure.

**Say it aloud:** "Edges only get added and I only need connectivity, so union-find beats running a search per query."
