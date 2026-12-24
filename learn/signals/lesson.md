A signal is a notification that the kernel delivers to a process, possibly between any two instructions. You need signals to shut down cleanly, to look after child processes and to understand crashes. They're also one of the easiest ways to write a program that deadlocks once a month.

## The basics

Each signal has a number and a default action:

| Signal | Sent when | Default |
|---|---|---|
| `SIGINT` | Ctrl+C | End |
| `SIGTERM` | `kill`, or a service manager stopping you | End |
| `SIGKILL` | `kill -9`, or the OOM killer | End. Can't be caught |
| `SIGSEGV`, `SIGBUS` | An invalid memory access | End, with a core dump |
| `SIGCHLD` | A child ended | Ignored |
| `SIGPIPE` | Writing to a pipe or socket that nobody reads | End |

For each signal, a process can keep the default, ignore it, or install a **handler**. `SIGKILL` and `SIGSTOP` can't be changed.

```cpp
struct sigaction sa{};
sa.sa_handler = on_term;
sigemptyset(&sa.sa_mask);
sigaction(SIGTERM, &sa, nullptr);
```

Prefer `sigaction` to the older `signal` function, whose details vary between systems.

## What a handler may do

A handler interrupts your code at an arbitrary point. Suppose that's in the middle of `malloc`, which holds a lock and has half updated its lists. If the handler calls `malloc` as well, it waits for a lock that can't be released until the handler returns. That's a deadlock with one thread.

So a handler may call only **async-signal-safe** functions. The list includes `write`, `_exit`, `kill`, `sem_post`, `waitpid` and `clock_gettime`. It does **not** include `malloc`, `new`, `printf`, `std::string`, or anything that takes a lock.

For variables, use a lock-free `std::atomic`, or a `volatile std::sig_atomic_t`. A plain `bool` won't do: the compiler may read it once and never again. If your handler makes calls that can change `errno`, save it first and restore it at the end.

So the standard handler is one line:

```cpp
std::atomic<bool> stop{false};
void on_term(int) { stop = true; }
```

The main loop sees the flag, leaves, and cleans up as normal code.

## Interrupted system calls

If a handler runs while a thread is blocked in a call such as `read`, one of two things happens:

- **Without `SA_RESTART`**, the call fails with `EINTR`. The code must check for it, and usually try again.
- **With `SA_RESTART`**, the kernel restarts the call, and your loop doesn't notice.

For a shutdown flag you want the first, or the thread will sleep on in `read`. Some calls are never restarted, whatever the flag says. `poll`, `epoll_wait` and `nanosleep` are among them.

The flag has a race, though:

```cpp
while (!stop) {
    // a signal arriving exactly here is missed
    read(fd, buf, n);
}
```

If the signal lands after the check and before `read` blocks, the flag is set and the thread sleeps anyway. `ppoll` and `sigsuspend` exist to close the gap: they unblock the signal and start to wait in one step.

## Blocking signals

Each **thread** has a signal mask. A blocked signal isn't lost. It stays **pending**, and is delivered when it's unblocked.

Ordinary signals don't queue. If three `SIGCHLD`s arrive while it's blocked, you get one. So on each `SIGCHLD`, collect children in a loop until none is left:

```cpp
while (waitpid(-1, &status, WNOHANG) > 0) {}
```

(Signals from `SIGRTMIN` upwards, the "real-time" signals, do queue.)

## Threads

Handlers belong to the whole process, and masks belong to each thread. A signal sent to the process, such as `SIGTERM`, goes to **any one** thread that hasn't blocked it. That might be your hot thread, in the middle of an order.

The usual design blocks the signals in `main`, **before** any thread starts, because new threads inherit the mask. Then one thread deals with them, using `sigwait` or `signalfd`.

## signalfd

`signalfd` gives you a descriptor that becomes readable when a signal is pending. Block the signals first, then read them like data:

```cpp
sigset_t set;
sigemptyset(&set);
sigaddset(&set, SIGTERM);
pthread_sigmask(SIG_BLOCK, &set, nullptr);
int fd = signalfd(-1, &set, SFD_NONBLOCK | SFD_CLOEXEC);
// add fd to epoll, then read signalfd_siginfo structures from it
```

There's no handler, so there are no restrictions on what you may call, and no race. This is the best choice for a program that already has an event loop. The older **self-pipe** trick does the same with plain POSIX calls: the handler writes one byte to a pipe that the loop watches.

## Across fork and exec

- `fork`: the child inherits handlers and the mask, but no pending signals.
- `exec`: handlers go back to the default, since their code is gone. **Ignored signals stay ignored, and the mask is kept.** If you block `SIGTERM` and then start a helper, the helper is deaf to `SIGTERM` unless you restore the mask in the child first.

## Common mistakes

- **Logging or allocating in a handler.** It works for months.
- **Expecting `SIGKILL` to run your clean-up.** It can't. Design so that a sudden death is safe.
- **Forgetting `SIGPIPE`.** A peer closes its connection, and your gateway disappears without a word. Use `MSG_NOSIGNAL` on `send`, or ignore the signal.
- **Counting signals.** Several can merge into one.
- **Catching `SIGSEGV` and carrying on.** The state is unknown. Write a short message with `write`, then let the process die with a core dump.

## In an interview

"How do you shut down cleanly on `SIGTERM`?" is the usual question. Start with the flag. Then point out the race and the `EINTR` behaviour yourself, and finish with `signalfd`.

Worth being able to say: "The handler can interrupt `malloc` while it holds its lock, so it only sets an atomic flag, or I avoid handlers and read the signals from a signalfd."
