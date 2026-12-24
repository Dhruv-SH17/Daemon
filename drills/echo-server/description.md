## Task

Write the two halves of a small TCP server.

```cpp
int listen_on_loopback(std::uint16_t& port);
void serve_one(int listener);
```

## Requirements

**`listen_on_loopback`** creates a TCP socket that listens on `127.0.0.1` only, on a free port chosen by the kernel. It stores that port in `port`, as an ordinary number, and returns the socket. If anything fails, it returns -1 and leaks nothing.

**`serve_one`** accepts one connection and sends back every byte it receives, in order, until the client finishes sending. Then it closes that connection and returns. It doesn't close `listener`, so it can be called again for the next client.

- The client may finish sending (`shutdown(fd, SHUT_WR)`) and then wait for the rest of the echo.
- If the client disappears, `serve_one` closes its side and returns. It mustn't end the process.
- `serve_one` may block. Don't start threads.

## Example

```cpp
std::uint16_t port = 0;
int listener = listen_on_loopback(port);
serve_one(listener);         // in one thread
// another thread connects to 127.0.0.1:port, sends "ping", and reads back "ping"
```
