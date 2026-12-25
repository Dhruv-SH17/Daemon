Splitting a system into processes keeps a crash contained. The parts then need a way to talk. The choice ranges from "the kernel copies the data for you" to "the kernel isn't involved at all", and the difference in delay is about a hundred times.

## The options

| Mechanism | Kernel work per message | Good for |
|---|---|---|
| Pipe | Two system calls, two copies | Connecting programs, simple streams |
| Unix domain socket | Two system calls, two copies | Requests and replies, passing descriptors |
| TCP on the same machine | As above, plus the network stack | Code that may move to another machine |
| Shared memory | None | High rates, low latency |
| `eventfd`, futex | One call to wake, one to sleep | Waking somebody, beside shared memory |

As a rough guide, a message through a pipe or a Unix socket takes a few microseconds, and most of that is waking the other side. Through shared memory, with both sides spinning on their own cores, it takes around 100 ns: the time to move a cache line or two between cores.

## Pipes

`pipe` gives two descriptors: a read end and a write end. After a `fork`, both processes have both ends, so each closes the one it doesn't use.

```cpp
int fds[2];
pipe2(fds, O_CLOEXEC);
if (fork() == 0) {
    dup2(fds[1], STDOUT_FILENO);   // stdout is now the pipe
    execlp("ls", "ls", nullptr);
    _exit(127);
}
close(fds[1]);                     // or read never returns 0
```

The rules that people get wrong:

- **End of file** comes only when **every** copy of the write end is closed, in every process.
- **A pipe has a limited size**, 64 KiB by default. A writer blocks when it's full. If two processes each wait for the other to read, that's a deadlock.
- **Writing with no reader left** raises `SIGPIPE`, which ends the process by default. If it's blocked or ignored, `write` fails with `EPIPE`.
- **Writes of up to 4,096 bytes (`PIPE_BUF`) are atomic.** Larger ones from several writers can be mixed together.

## Unix domain sockets

They look like network sockets, but stay on one machine. They work in both directions. They can keep message boundaries, with `SOCK_SEQPACKET` or `SOCK_DGRAM`. They can also do something that pipes and shared memory can't: **pass an open descriptor** to another process, with an `SCM_RIGHTS` message. That's a tidy way to hand over a shared memory block, or a connection.

## Shared memory

Two processes map the same physical pages. After that, a write by one is seen by the other through ordinary cache coherency, exactly as between threads.

| How to share it | |
|---|---|
| Related processes | `mmap(MAP_SHARED \| MAP_ANONYMOUS)` before `fork` |
| By name | `shm_open`, then `ftruncate` and `mmap`. It appears as a file in `/dev/shm` |
| By descriptor | `memfd_create`, then pass the descriptor over a Unix socket |

Everything you know from threads still applies. You need atomics or locks, and a [lock-free ring](/problems/spsc-queue) works unchanged. Four extra rules come on top:

1. **No pointers.** The block may be mapped at a different address in each process. Store indices, or offsets.
2. **No hidden pointers either.** So no `std::string`, no `std::vector`, and no virtual functions.
3. **Only lock-free atomics.** Others use a lock inside each process, which isn't shared. Check with `is_always_lock_free`.
4. **Agree on the layout.** Two programs built at different times may disagree. Put a magic number, a version and a size at the start, and check them on opening.

## Futexes

Shared memory has no way to say "wake me when it changes". Spinning works, but it uses up a core. The **futex** fills the gap, and `std::mutex`, condition variables and semaphores on Linux are all built from it.

A futex is a 32-bit integer in your own memory. The kernel offers two operations on its address:

- **Wait**(address, expected): if the value is still `expected`, sleep. Otherwise return at once.
- **Wake**(address, n): wake up to n sleepers.

The comparison is the clever part. Without it, the value could change between your check and your sleep, and the wake-up would be lost.

So a mutex can work like this: 0 is free, 1 is locked, and 2 is locked with waiters. To lock, swap 0 for 1, with no system call. Only if that fails do you set 2 and wait. To unlock, swap in 0, and call the kernel only if the old value was 2. **Without contention, the kernel never hears about it.** You'll write this in a drill.

A futex also works between processes, if it's in shared memory and you leave out the `PRIVATE` flag. For pthread mutexes, set `PTHREAD_PROCESS_SHARED`.

## When the other side dies

This is the question that separates designs. If a process dies while it holds a lock in shared memory, nobody will unlock it.

- A **robust** pthread mutex tells the next locker, with `EOWNERDEAD`, that the data may be inconsistent.
- A single-producer ring needs no lock. If the producer dies before it publishes, the reader just never sees that message.
- A **heartbeat**, which is a counter that the producer keeps raising, lets the reader notice that it has stopped.

With pipes and sockets, the kernel does this for you: you get end of file, or an error.

## Common mistakes

- **Waiting for a child before reading its output.** It works until the output passes 64 KiB.
- **Leaving a spare copy of the write end open**, in the parent or in another child.
- **Putting a `std::mutex` in shared memory.** The standard doesn't support it. Use a pthread mutex with the shared attribute.
- **Leaving the file in `/dev/shm`** after a crash, so the next run attaches to stale data. Check the version and a start-up id.

## In an interview

If you're asked "which IPC would you use here?", ask about the rate, the latency target and what should happen when one side dies. Then choose. For market data inside one machine, the usual answer is a ring in shared memory with a sequence number.

Worth being able to say: "Shared memory is the fastest because the kernel only does the set-up. The price is that I handle synchronisation, layout and crashes myself."
