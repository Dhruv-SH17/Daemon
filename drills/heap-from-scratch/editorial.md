A heap keeps one rule: no item is smaller than its parent. That's weaker than sorted order, which is why it's cheaper to maintain.

- **Push**: put the item at the end, then swap it up while it's smaller than its parent.
- **Pop**: swap the root with the last item, remove the last, then sift the new root down. Always compare with the smaller child, or the swap breaks the rule for the other one.
- **Build**: sift down from the last parent to the root. Half the items are leaves and do no work, a quarter move at most one step, and so on. The total is O(n). Pushing one at a time is O(n log n) in the worst case.

The tree lives in one array with no pointers. Even so, a large heap misses the cache on most of its deeper steps. A 4-ary heap, with four children per node, has half the depth and usually fewer misses.

**Say it aloud:** "Building bottom-up is linear, because most nodes are near the leaves and have almost no distance to fall."
