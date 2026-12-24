This is a topological sort with a decision attached. A depth-first search finishes a target only after its deps, so by the time you decide about a target, its deps are settled. Adding stale targets as they finish gives a valid order for free.

Three states per target find cycles: if the search reaches a target that's still in progress, the path has come back to itself.

Comparing timestamps with direct deps alone is the classic mistake. It misses `app`, whose own object files look old until they're rebuilt. A second run would then rebuild it, which is why "build it again" sometimes seems to help.

Kahn's algorithm works too, and avoids deep recursion. Each has O(V + E) cost.
