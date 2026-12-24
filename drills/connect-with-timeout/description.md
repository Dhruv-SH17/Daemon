## Task

A blocking `connect` to a host that doesn't answer can wait for about two minutes on Linux. Write one that gives up when told to.

```cpp
int connect_with_timeout(const sockaddr_in& address, std::chrono::milliseconds timeout);
```

## Requirements

- On success, return a connected TCP socket. It must still be non-blocking.
- On failure, return -1, set `errno` to the reason, and leak no descriptor. If nothing answers in time, `errno` is `ETIMEDOUT`. If the port is closed, it's `ECONNREFUSED`.
- Wait without using the CPU. Don't loop over `connect` or sleep between attempts.
- Signals may interrupt the wait. They mustn't make it fail, or last noticeably longer than `timeout`.

## Example

```cpp
int fd = connect_with_timeout(address, std::chrono::milliseconds(200));
if (fd < 0) std::perror("connect");
```
