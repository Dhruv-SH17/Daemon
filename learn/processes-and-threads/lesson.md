Every trading system is a set of processes, and each one is a set of threads. The choice between them decides what is shared, what happens in a crash, and how fast data moves. Interviewers use this topic to check that you have a precise picture and not just a definition.

## What each one owns

A **process** is a running program with its own resources. A **thread** is one flow of execution inside it.

| Belongs to the process | Belongs to each thread |
|---|---|
| Address space: code, heap, globals, mappings | Registers and program counter |
| Open file descriptors | Stack |
| Signal handlers | Signal mask |
| User id, working directory | `errno` and other `thread_local` data |
| | Scheduling policy and CPU affinity |

Threads can share data just by passing a pointer. The price is that any of them can corrupt the others, and a crash in one ends them all. Processes are isolated: if a feed handler crashes, the order gateway in another process carries on.

To Linux, both are **tasks**. The `clone` system call makes a new task, and its flags say what to share. Creating a thread shares the address space and the descriptors, and `fork` shares neither. The scheduler treats every task alike.

## fork

`fork` makes a copy of the calling process. It returns twice: 0 in the child, and the child's process id in the parent.

```cpp
pid_t pid = fork();
if (pid == 0) {
    _exit(work());          // child
}
int status;
waitpid(pid, &status, 0);   // parent
```

The child gets the same memory contents, but not the same memory. The kernel copies the page tables and shares the pages until somebody writes to them. This is **copy-on-write**, and it's covered in [Virtual memory and paging](/learn/virtual-memory-and-paging). So the cost of `fork` grows with the memory in use. On a Zen 5 laptop in WSL, forking a tiny process, exiting and waiting took about 0.2 ms. With 512 MiB in use, it took about 12 ms.

The child also gets copies of the parent's **descriptors**. Each copy refers to the same open file, so the two processes share one file position.

It gets only **one thread**: the one that called `fork`. If another thread held a lock at that moment, such as the one inside `malloc`, it stays locked in the child for ever. So in a program with several threads, the child should only make async-signal-safe calls before it execs. [Signals](/learn/signals) has the list.

## exec

`exec` replaces the program in the current process with another one. The process id stays the same, and so do the open descriptors, unless they're marked **close-on-exec** (`O_CLOEXEC`). Memory, threads and signal handlers all go.

If `exec` works, it never returns. Any code after it runs only if it failed:

```cpp
execvp(args[0], args);
_exit(127);          // only reached on failure
```

Having two steps looks odd at first. The gap between them is the point: that's where the child redirects its output, closes descriptors or changes its priority, before the new program starts.

## wait, zombies and orphans

When a process ends, the kernel keeps its exit status until the parent collects it with `waitpid`. Until then it's a **zombie**. It uses no memory or CPU, but it takes up a process id. A server that never waits for its children will run out of them.

If the parent ends first, the child is an **orphan**. It gets a new parent, normally process 1, which will collect it.

The status is packed. Use the macros:

- `WIFEXITED(s)`: it ended normally, and `WEXITSTATUS(s)` is the code, from 0 to 255.
- `WIFSIGNALED(s)`: a signal killed it, and `WTERMSIG(s)` says which.

## exit and _exit

`exit` runs `atexit` handlers, destroys globals and flushes the `stdio` buffers. `_exit` goes straight to the kernel.

A forked child should normally use `_exit`. Its `stdio` buffers are copies of the parent's, so flushing them prints the parent's text a second time. If the parent has printed `hi` into a pipe without flushing, and the child calls `exit`, the reader gets `hi` twice.

## Threads or processes?

| | Threads | Processes |
|---|---|---|
| Creation | Tens of microseconds | Hundreds, and more with a large parent |
| Sharing data | A pointer | Shared memory, a pipe or a socket |
| A crash | Ends everything | Is contained |
| Deploying | All together | One at a time |

A common layout in trading combines both. A feed handler, a strategy and a gateway are separate processes, so that each can be restarted alone. They exchange messages through rings in shared memory, which is as fast as sharing between threads.

Whichever you use, create them at start-up. Creating a thread for each message costs far more than handling the message.

## Common mistakes

- **Letting the child fall through** into the parent's code. Every path in the child must end in `exec` or `_exit`.
- **Reading `WEXITSTATUS` without checking `WIFEXITED`.** A crash then looks like exit code 0.
- **Never calling `waitpid`**, and collecting zombies.
- **Forking in a program with several threads**, then allocating or logging in the child.
- **Leaking descriptors into child programs.** Open everything with the close-on-exec flag.

## In an interview

You'll be asked for the difference, and then pushed on details: what's shared, what `fork` copies, what a zombie is. Start with what each one owns, then talk about failure and communication costs. If you're asked to write code, say aloud which process each line runs in.

Worth being able to say: "Threads share an address space, so sharing is free and isolation is gone. Processes are the reverse, and shared memory gives you back the speed."
