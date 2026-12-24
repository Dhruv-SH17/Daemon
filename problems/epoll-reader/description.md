## Prerequisites

**What you should already know**

- What a socket is, and that TCP delivers a stream of bytes, not messages
- The Linux `read` and `close` calls, and `errno`
- Length-prefixed messages

**What to study first**

- [epoll(7)](https://man7.org/linux/man-pages/man7/epoll.7.html), especially the part on level-triggered and edge-triggered
- [read(2)](https://man7.org/linux/man-pages/man2/read.2.html), and what each return value means
- Non-blocking descriptors: `O_NONBLOCK` in [fcntl(2)](https://man7.org/linux/man-pages/man2/fcntl.2.html)
- In Daemon: problems 1, RAII File Descriptor, then 20, Binary Market Data Parser

## Task

Write a class that reads messages from many stream descriptors on one thread, using Linux `epoll` in edge-triggered mode. In edge-triggered mode, epoll reports that new data has arrived, not that unread data is still waiting.

```cpp
enum class CloseReason { eof, truncated, oversized, error };

class FrameReader {
public:
    explicit FrameReader(std::size_t max_frame);
    ~FrameReader();
    FrameReader(const FrameReader&) = delete;
    FrameReader& operator=(const FrameReader&) = delete;

    bool add(int fd);

    template <class Handler>
    std::size_t poll_once(int timeout_ms, Handler& handler);
};
```

The handler has two functions:

```cpp
void on_frame(int fd, std::span<const std::byte> payload);
void on_close(int fd, CloseReason reason);
```

## Frames

Each frame is a 4-byte **big-endian** unsigned length, followed by that many bytes of payload. The length doesn't count itself. A length of 0 is valid, and gives an empty payload. A length above `max_frame` is not allowed.

## Requirements

**`add(fd)`** starts watching a descriptor, such as a socket or a pipe.

- It makes the descriptor non-blocking, and registers it with `EPOLLET`. The tests check this.
- It returns `false` if the descriptor can't be watched, or is already being watched.
- If it returns `true`, the reader owns the descriptor and must close it. If it returns `false`, the caller's ownership is unchanged.
- Data that arrived before the call must still be read.

**`poll_once(timeout_ms, handler)`** calls `epoll_wait` once with that timeout, and handles every descriptor it reports.

- It reads each reported descriptor until there is nothing left to read, or the connection is closed.
- It calls `on_frame` for each complete frame, in the order they were sent on that descriptor. The order between descriptors doesn't matter. The payload only needs to stay valid during the call.
- It returns how many descriptors `epoll_wait` reported. If none were ready before the timeout, that's 0. When many are ready, one call may handle only some of them, but it must handle at least one.

**Closing.** The reader stops watching the descriptor and calls `on_close` once, after all of its complete frames. The descriptor must be closed by the time `poll_once` returns.

| Reason | When |
|---|---|
| `eof` | The peer closed the stream, and no partial frame is left |
| `truncated` | The peer closed the stream part-way through a frame, in the header or the payload |
| `oversized` | A header gives a length above `max_frame`. Close as soon as those 4 bytes are read, without waiting for the payload, and ignore the rest of the stream |
| `error` | `read` failed for a reason other than `EAGAIN`, `EWOULDBLOCK` or `EINTR` |

**Destruction** closes every descriptor the reader still owns, and the epoll descriptor. It doesn't call `on_close`.

## Constraints

- A descriptor's number can be reused. After a close, `add` may be given the same number for a new connection, which starts fresh.
- The handler doesn't throw, and doesn't call the reader.
- Everything runs on one thread. The tests use only local pipes and socket pairs.

## Example

```cpp
int s[2];
socketpair(AF_UNIX, SOCK_STREAM, 0, s);
FrameReader reader(1024);
reader.add(s[0]);                     // true

write(s[1], "\0\0\0\2hi\0\0", 8);     // one whole frame, and half of the next header
reader.poll_once(0, handler);         // on_frame(s[0], "hi"), returns 1

write(s[1], "\0\1!", 3);              // the rest of the second frame
reader.poll_once(0, handler);         // on_frame(s[0], "!"), returns 1

close(s[1]);
reader.poll_once(0, handler);         // on_close(s[0], CloseReason::eof), returns 1
reader.poll_once(0, handler);         // returns 0
```

## Why this matters

Order entry sessions, and many market data feeds, arrive over TCP. TCP carries a stream of bytes and keeps no message boundaries. One thread serving many connections has to handle partial reads and partial messages correctly. The classic edge-triggered bug, stopping before `EAGAIN`, makes a connection hang until its next packet arrives. It can hide in testing for a long time.
