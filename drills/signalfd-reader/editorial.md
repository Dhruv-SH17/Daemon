Block the signals, create the descriptor, read structures from it. Because this is ordinary code, `next`'s caller may allocate, log and take locks, none of which a handler may do.

Three things to know in practice:

- **Block before you start any thread.** New threads inherit the mask. If one thread leaves the signal unblocked, the kernel can deliver it there.
- **Unblock in the child before an exec.** The signal mask survives `exec`, so the new program could start out deaf to `SIGTERM`.
- **Standard signals don't queue.** Two `SIGCHLD`s may arrive as one, so on each one call `waitpid(-1, ..., WNOHANG)` until it has nothing more.

**Say it aloud:** "With signalfd, a signal is just another readable descriptor in my epoll loop, so there's no async-signal-safety problem."
