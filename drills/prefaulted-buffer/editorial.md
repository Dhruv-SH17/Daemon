`mmap` returns quickly because it only records a range of addresses. The first access to each page traps into the kernel, which finds a free page, fills it with zeros and updates the page table. That takes hundreds of nanoseconds or more, on whichever thread gets there first.

Writing one byte to each page moves that cost to construction. The `volatile` stops the compiler from dropping stores of 0 as redundant. `MAP_POPULATE` does the same job in one call, but `mmap` doesn't report a failure to populate.

In production you'd add `mlock`, or `mlockall(MCL_CURRENT | MCL_FUTURE)` at start-up, so that the pages also stay in RAM. Avoid `fork` afterwards: it marks private pages read-only for copy-on-write, so every page faults once more on its next write.

**Say it aloud:** "I touch every page with a write at start-up, because a read only maps the shared zero page."
