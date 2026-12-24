The kernel keeps both counters for every thread. `RUSAGE_THREAD` reads the calling thread's own, and `RUSAGE_SELF` adds up the whole process. The same figures are in `/proc/<pid>/task/<tid>/status`, so you can watch a live program from outside.

Both kinds matter on a hot thread. Voluntary switches mean that it blocked, for example on a lock or a read. Involuntary ones mean that something else was scheduled on its core.

**Say it aloud:** "A pinned, spinning thread on an isolated core should show close to zero of both. If the involuntary count climbs, the core isn't really mine."
