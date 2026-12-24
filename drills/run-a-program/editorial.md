Exec replaces the program, so success has no return value to look at. The trick is a pipe marked close-on-exec:

- **The exec works:** the kernel closes the child's write end, and the parent reads end of file (0 bytes).
- **The exec fails:** the child writes `errno`, and the parent reads 4 bytes.

The parent reaps the child in both cases. An exit code of 127 alone can't do this job, because a shell uses 127 too, and so may any program.

The argument array is built before `fork`. In a program with several threads, only the calling thread exists in the child. If another thread held the `malloc` lock at that moment, it's locked for ever in the child, so allocating there can deadlock.

**Say it aloud:** "The pipe is close-on-exec, so end of file means the exec succeeded."
