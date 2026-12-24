True LRU would need a list update on every memory access, which no kernel can afford. The hardware does give one bit for free: x86-64 sets an "accessed" bit in the page table entry when a page is used. The clock algorithm turns that bit into a good guess at what is cold.

The loop always ends. After one full turn every bit is clear, so the hand stops where it started. A miss can take O(n), but each step clears a bit that some earlier access set, so the cost is O(1) amortised.

Linux used two lists of pages, active and inactive, on the same principle, and newer kernels can use a multi-generational version. The idea also appears in database buffer pools.

**Say it aloud:** "Clock is LRU with one bit of history, so a hit costs a single store."
