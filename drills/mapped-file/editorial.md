`mmap` makes the file's pages in the page cache appear in your address space. `read` would copy them into a buffer of yours. Here, the first access to each page takes a page fault, which is a cheap one if the page is already cached, and a disk read if not.

It suits large files that are read in random order, or shared between processes. For one pass from start to end, `read` with a large buffer is often just as fast, because it avoids the faults.

The danger is in error handling. A disk error, or another process that truncates the file, shows up as a `SIGBUS` signal in the middle of ordinary code, and not as a return value.

**Say it aloud:** "The mapping keeps the file alive, so I close the descriptor straight away."
