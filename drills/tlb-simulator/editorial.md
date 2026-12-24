The key is the pair of page number and address space id. Leaving out the id would let one process use another's translations, which is a security hole rather than a slow-down. Processors without ids have to flush the whole TLB on each context switch instead.

A vector in order of use keeps the code short: the front is the most recent and the back is the victim. With a few dozen entries, moving them costs little. For thousands, use the hash map and linked list of an LRU cache.

`invalidate` is what the kernel does after it unmaps a page. The other cores have TLBs of their own, so it must interrupt them to do the same. That's a **TLB shootdown**, and a source of jitter if another thread in your process keeps calling `munmap` or `free`.
