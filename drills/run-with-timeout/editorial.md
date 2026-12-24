`waitpid` can't time out, so the wait has to be turned into something that `poll` understands. A **pidfd** (Linux 5.3) is a descriptor that refers to a process, and it becomes readable when the process ends. Before it existed, people blocked `SIGCHLD` and called `sigtimedwait`, which also works.

The process group handles grandchildren. `sh -c "sleep 60 & wait"` has two processes, and killing only the shell leaves `sleep` running with init as its new parent. A program that calls `setsid` still escapes. A container runtime or a service manager uses a control group to catch those.

Real services send `SIGTERM` first, allow a grace period, then send `SIGKILL`, so that the program can flush its files.

A process id is only safe to signal while you haven't reaped it. After `waitpid`, the kernel may give the number to another process.

**Say it aloud:** "I give the child its own process group, so the timeout can kill the whole tree and not just the shell."
