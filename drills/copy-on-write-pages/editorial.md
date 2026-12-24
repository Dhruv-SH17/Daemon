Each process has a table of frame numbers, and each frame counts its users. `fork` copies the table and raises the counts. A write looks at the count: 1 means write in place, and more means take a new frame and let go of the old one.

The real kernel does the same with hardware help. After a fork, it marks the private writable pages **read-only in both processes**. The next write traps, and the page-fault handler decides whether to copy or just make the page writable again.

Two costs follow, and both come up in interviews:

- `fork` still copies the page tables, so it takes longer in a process with more memory.
- The **parent** pays too. Its first write to each page after a fork faults, even if the child has already gone.

**Say it aloud:** "Fork copies the page tables, not the pages, and each side pays a fault on its first write."
