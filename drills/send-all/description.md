## Task

These two helpers move a whole message through a **blocking** stream socket. The versions you're given pass a quick test, then fail in production. Fix them.

```cpp
bool send_all(int fd, std::span<const std::byte> data);
bool receive_exactly(int fd, std::span<std::byte> out);
```

## Requirements

- `send_all` returns `true` once every byte has been handed to the kernel, in order, and `false` if the connection fails.
- `receive_exactly` returns `true` once `out` is full. It returns `false` if the peer closes the connection first, or on an error. It mustn't take bytes from the socket beyond those that fit in `out`.
- `send` and `recv` may transfer fewer bytes than asked.
- If a signal interrupts a call (`EINTR`), carry on.
- Sending to a connection that the peer has closed must return `false`, not end the process.
- An empty span succeeds at once.
- Don't close the socket.

## Example

```cpp
int s[2];
socketpair(AF_UNIX, SOCK_STREAM, 0, s);
send_all(s[0], std::as_bytes(std::span("hello", 5)));   // true
std::array<std::byte, 5> in;
receive_exactly(s[1], in);                              // true
close(s[0]);
receive_exactly(s[1], in);                              // false
```
