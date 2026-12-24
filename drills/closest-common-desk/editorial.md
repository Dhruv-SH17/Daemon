Each call answers for its subtree: null if it has neither desk, the desk it found if it has one, or the answer if it has both. If both sides report something, they meet here.

Stopping at `a` without looking below it is safe because both desks are known to be in the tree. If `b` isn't found anywhere else, it must be under `a`, and `a` is then the answer. If either desk might be missing, you need to count how many you found.

**Complexity:** O(n) time and O(depth) stack. For many queries on one tree, compute depths and parents once, or use binary lifting for O(log n) per query.

**Say it aloud:** "I define what the function returns for a subtree, then combine the two sides. That's how I approach any tree recursion."
