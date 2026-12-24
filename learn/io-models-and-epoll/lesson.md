A gateway may have hundreds of connections, and any of them could speak next. How a program waits for all of them decides its latency and its shape. It's also a favourite topic, because the details of `read` and `epoll` catch out people who have only used a library.

## What read really returns

Start here, because everything else depends on it. `read(fd, buf, n)` on a socket or pipe has four outcomes:

| Result | Meaning | What to do |
|---|---|---|
| More than 0 | That many bytes, possibly **fewer than n** | Use them, and keep your place |
| 0 | End of file: the other side closed | Close |
| -1, `EINTR` | A signal arrived first | Try again |
| -1, `EAGAIN` | Non-blocking, and nothing is there now | Come back later |

Any other error ends the connection. TCP is a stream of bytes, so a single `read` can return half a message, or three and a half. `write` can be partial as well.

## The models

**Blocking I/O.** The thread sleeps in `read` until data arrives. It's simple, but one thread can wait for only one connection.

**Non-blocking.** With `O_NONBLOCK`, `read` returns `EAGAIN` rather than sleep. Alone, that means asking every socket again and again. For a few sockets and a dedicated core, that's a real design, called busy polling.

**Readiness.** Ask the kernel to tell you which descriptors are ready, then read them. That's `select`, `poll` and `epoll`.

**Completion.** Ask the kernel to do the read, and tell you when it's **finished**. That's `io_uring`.

## epoll

With `select` and `poll`, you pass in the whole list on each call, and the kernel checks every entry. With 10,000 connections and 10 ready, that's mostly wasted work. `select` also can't handle descriptors of 1,024 and above.

`epoll` keeps the list in the kernel:

```cpp
int ep = epoll_create1(EPOLL_CLOEXEC);

epoll_event ev{};
ev.events = EPOLLIN;
ev.data.fd = sock;                       // handed back to you later
epoll_ctl(ep, EPOLL_CTL_ADD, sock, &ev);

epoll_event ready[64];
int n = epoll_wait(ep, ready, 64, -1);   // sleeps until something is ready
for (int i = 0; i < n; ++i) handle(ready[i].data.fd);
```

As data arrives, the kernel adds the descriptor to a ready list. So the cost of `epoll_wait` depends on how many are ready, and not on how many are watched.

## Level and edge

- **Level-triggered** (the default) reports a descriptor as long as it **is** readable. If you leave data behind, the next call reports it again.
- **Edge-triggered** (`EPOLLET`) reports it when new data **arrives**. If you leave data behind, you may never be told about it again.

So edge-triggered has a strict rule: make the descriptor non-blocking, and read until `EAGAIN`. It saves some `epoll_wait` calls. It also brings a risk: one busy connection can keep you reading while the others wait. [The epoll reader problem](/problems/epoll-reader) is about doing this correctly.

If you aren't sure, choose level-triggered.

## Writing

Sockets are nearly always writable, so don't watch for `EPOLLOUT` all the time, or a level-triggered loop will spin. Write directly. If you get `EAGAIN`, keep what's left in a buffer and watch for `EPOLLOUT` until it's gone.

## Traps in event loops

- **Stale events.** `epoll_wait` returns a batch. Handling the first event may close the connection of the second. By then its number may even belong to a new connection. Check again before each call.
- **Closing isn't always removing.** If the descriptor was duplicated, by `dup` or `fork`, closing one copy leaves it registered, and events keep coming. Use `EPOLL_CTL_DEL` first.
- **Regular files don't work.** `epoll_ctl` refuses them with `EPERM`, because a file always counts as ready. A read may still wait for the disk.
- **Other threads can't wake the loop** unless they have a descriptor to do it with. That's what `eventfd` is for. Likewise, `timerfd` turns timers into descriptors, and `signalfd` does so for signals.

## io_uring

`io_uring` (Linux 5.1 and later) is built from two rings in memory that your program and the kernel share:

```
your program  -- submission queue -->  kernel
your program  <-- completion queue --  kernel
```

You write requests into the first ring: "read 4 KiB from this descriptor into this buffer". One system call, `io_uring_enter`, submits as many as you like. Results appear in the second ring, in any order, each with a tag that you chose. If you've written a [ring buffer for two threads](/problems/spsc-queue), you know how it works inside: each side owns one index and publishes it with a release store.

It has three advantages: many operations for one system call, true asynchronous access to **files**, and a mode (`IORING_SETUP_SQPOLL`) where a kernel thread watches the ring, so that submitting may need no system call at all.

It also has costs. The buffer must stay valid until the completion arrives. The interface is larger, and the kernel code has had security holes, so some environments turn it off.

## What fast systems do

An `epoll_wait` that sleeps pays for a wake-up, which is several microseconds. So a latency-critical thread usually doesn't sleep. In rising order of effort:

1. Call `epoll_wait` or `recv` in a loop, without sleeping, on its own core.
2. Let the kernel poll the card directly, with `SO_BUSY_POLL`.
3. Leave the kernel out: [Kernel bypass](/learn/kernel-bypass).

`epoll` remains the right tool for the many connections that aren't critical.

## Common mistakes

- **One read per event with `EPOLLET`.**
- **Treating 0 as "no data".** It means that the other side has closed.
- **Edge-triggered with a blocking descriptor.** The last read, which should return `EAGAIN`, sleeps for ever and stops the whole loop.
- **Doing slow work in the loop.** Every other connection waits for it.

## In an interview

Expect "what's the difference between `select` and `epoll`?", "level or edge?", and a request to write the read loop. Write the four outcomes of `read` first, as comments, then fill them in.

Worth being able to say: "epoll tells me that I can read, and io_uring tells me that the read is done."
