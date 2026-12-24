## Approach

Build the pipeline from left to right. For each program, make the pipe that it writes to, fork, connect its two ends to descriptors 0 and 1, and exec. Then close the parent's copies of those ends, and keep the read end for the next program. At the end, the parent holds two descriptors: the write end of the first pipe and the read end of the last.

```
parent --> [pipe 0] --> sort --> [pipe 1] --> uniq --> [pipe 2] --> parent
```

Then the parent feeds and drains at the same time with `poll`, and finally reaps each child by its id.

## The three deadlocks

**A write end left open.** A reader sees end of file only when the last copy of the write end is closed. `fork` copies every descriptor, so without close-on-exec, `uniq` would hold a copy of the write end of its own input, and wait for itself. The parent's copies matter just as much.

**Writing before reading.** A pipe holds 64 KiB by default. If the parent writes 10 MB into `cat` before it reads anything, `cat` fills the output pipe and stops, the input pipe fills, and the parent stops too. Small tests pass. `poll` with non-blocking descriptors fixes this. A second thread that does the writing would work too.

Non-blocking matters even with `poll`. On a pipe, `POLLOUT` means that there's room for some data, not for all of it, and a large blocking write would then sleep.

**Waiting before reading.** The same problem from the other end: `waitpid` on a program that's blocked, writing to a full pipe that nobody reads.

## SIGPIPE

When every reader has gone, a write raises `SIGPIPE`, which kills the process by default. For programs in a pipeline that's a feature: it's how `yes | head -n 1` ends. For the caller it's a disaster.

The solution blocks it for the calling thread, treats `EPIPE` as "it has read enough", removes the pending signal with `sigtimedwait`, and restores the mask. Blocking comes **after** the forks. A blocked mask, and an ignored signal, both survive `exec`, and then `yes` would behave differently from usual.

Setting `SIGPIPE` to `SIG_IGN` around the pump is simpler, and also correct here. It changes the action for the whole process, though, so a library shouldn't do it in a program with several threads. For sockets there's a better way: `send` with `MSG_NOSIGNAL`.

## Complexity

O(input + output) bytes are copied, plus one fork and exec for each program. Memory is the size of the output.

## Follow-up questions

- **How would you tell "couldn't start" from an exit code of 127?** With one more close-on-exec pipe for each child, on which it sends `errno` if the exec fails.
- **What if the caller has several threads?** Only the forking thread exists in the child, so make only async-signal-safe calls between `fork` and `exec`. Another thread could also fork between `pipe` and `fcntl`, which is why `pipe2` sets the flag in one step.
- **How would you add a time limit?** Put all the programs in one process group, give `poll` a timeout, and `kill(-pgid, SIGKILL)`.
- **`fork` is slow in a process with a lot of memory. Why, and what can you do?** It copies the page tables, and marks pages for copy-on-write. `posix_spawn` and `vfork` share the parent's memory until the exec, so they avoid both.
- **How does a shell return one status for a pipeline?** It uses the last program's. With `pipefail` set, it uses the last one that isn't 0.
