A `write` costs at least a hundred nanoseconds or so, however little it carries. Copying 10 bytes into a buffer costs a nanosecond or two. Buffering spreads one system call over hundreds of messages.

The cost is that data sits in your process until the flush. If the process crashes, it's lost. If a reader is waiting for it, it's late. That's why a request on a socket needs an explicit flush, and why `printf` output can vanish in a crash.

There are two buffers in play, and `flush` empties only the first:

1. Your buffer, emptied by `flush` or `fflush`.
2. The kernel's page cache, emptied to the disk by `fsync`.

After `flush`, the data survives a crash of the process. It takes `fsync` to survive a power cut.

**Say it aloud:** "Flush gets the data to the kernel. Fsync gets it to the disk."
