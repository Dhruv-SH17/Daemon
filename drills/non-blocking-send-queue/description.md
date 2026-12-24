## Task

A non-blocking socket accepts as much as fits in its buffer, then refuses more. The rest has to wait until the socket is writable again. Write the class that looks after it.

```cpp
class SendQueue {
public:
    explicit SendQueue(int fd);          // non-blocking, owned by the caller

    bool send(std::string_view message);
    bool flush();                        // called when the socket is writable
    std::size_t pending() const;         // bytes accepted by send but not yet by the kernel
};
```

## Requirements

- `send` passes as much of the message to the kernel as it will take now, and keeps a copy of the rest. If earlier bytes are waiting, they must go first.
- `flush` sends as much of the waiting data as the kernel will take.
- Both return `true` if the connection is healthy, even if bytes are left over. They return `false` if it has failed. After a failure, the object won't be used again.
- Neither ever waits or spins. A full socket buffer is normal, not an error. `EINTR` isn't an error either.
- A closed peer must not end the process.

## Example

```cpp
SendQueue q(fd);
q.send(big_message);      // true, q.pending() == 180000
// ... epoll reports EPOLLOUT ...
q.flush();                // true, q.pending() == 0
```
