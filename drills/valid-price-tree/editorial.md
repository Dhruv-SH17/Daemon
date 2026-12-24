Comparing each node with its two children isn't enough. The rule covers whole subtrees, so a node deep on the right can still be too small for the root. Pass the limits down: going left lowers the upper limit, and going right raises the lower one.

Using `INT64_MIN` and `INT64_MAX` as starting limits breaks when a key has one of those values. Passing pointers to the limiting nodes, with null for "no limit", avoids that. `std::optional` does too.

**Alternative:** an in-order walk of a valid tree gives strictly increasing keys, so remember the previous key and compare.

**Complexity:** O(n) time, and O(depth) of stack. Say that a badly unbalanced tree makes the depth O(n).
