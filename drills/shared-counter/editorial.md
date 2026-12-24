`MAP_SHARED` tells the kernel not to use copy-on-write for this mapping, so after a fork both page tables keep pointing at the same frame for good.

Only **lock-free** atomics may be shared like this. A larger atomic would use a lock in a table inside each process, and the two processes would lock different ones. The `static_assert` states that.

Unrelated processes can't inherit a mapping, so they share by name (`shm_open`) or by passing a descriptor from `memfd_create` over a Unix socket.

**Say it aloud:** "Once it's mapped, shared memory costs nothing extra. The kernel isn't involved in each access, so I need atomics, just as I do between threads."
