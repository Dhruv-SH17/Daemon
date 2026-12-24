This is **topological sorting**, with Kahn's algorithm. Count the dependencies each service still waits for (its in-degree). Start everything at zero, and each time a service starts, reduce the count of those that depend on it.

Cycle detection comes free. Services in a cycle never reach zero, so the order comes out short. Comparing its length with n is the whole check, and it's the part people leave out.

A repeated dependency is harmless: it's counted twice and removed twice.

The `order` vector doubles as the queue, because services leave the queue in the order they entered.

**Complexity:** O(n + dependencies). The alternative is a depth-first search that lists services in reverse order of finishing. With chains 100,000 long, recursion could overflow the stack, so prefer this one.
