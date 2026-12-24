`post` is a Treiber push. `drain` takes the **whole list** in one `exchange`, and that's what makes this so much simpler than a stack with `pop`.

- **No ABA.** The exchange doesn't compare anything, so an out-of-date pointer can't fool it.
- **No reclamation problem.** Once the head is `nullptr`, no other thread can reach the nodes, so the consumer can delete them at once. Producers never read another thread's node.

A `load` followed by `store(nullptr)` would lose any message posted in between.

The exchange acquires, and each post releases. It reads the newest post directly. The earlier ones are covered too, because each later compare-exchange continues the same release sequence.

The cost is one allocation for each message, and one cache line that all the producers fight over. In a real system you'd take the nodes from a pool, or use a bounded ring.

**Say it aloud:** "Taking everything with one exchange avoids both ABA and safe reclamation, because the consumer owns the nodes outright."
