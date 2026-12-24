`syscall` saves the return address in `rcx` and the flags in `r11`, then jumps to the kernel's entry point. That's why the fourth argument moves from `rcx` to `r10`, and why both registers must be in the clobber list. The `memory` clobber matters as well. Without it, the compiler may assume that `read` left your buffer unchanged.

The kernel knows nothing about `errno`, which is a thread-local variable in libc. The range check matters because a successful `mmap` could return an address whose top bit is set on some systems. No valid result falls in the last 4095 values.

A bare call like this costs roughly 100 to 200 ns with today's security mitigations, before the kernel does any real work.

**Say it aloud:** "The kernel returns minus `errno`, and libc turns that into -1 and a thread-local."
