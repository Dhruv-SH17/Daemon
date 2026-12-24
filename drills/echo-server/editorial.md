Interviewers like this one because it's short and full of small traps:

- `htonl` and `htons` on the way in, `ntohs` on the way out.
- `INADDR_LOOPBACK`, not `INADDR_ANY`, unless you mean to accept connections from other machines.
- `accept` returns a **new** descriptor for each connection. The listener stays open.
- TCP is a stream, so one `recv` isn't one message. Echo whatever arrives, and stop when `recv` returns 0.
- `MSG_NOSIGNAL`, so a vanished client doesn't kill the server.

With a fixed port you'd also set `SO_REUSEADDR` before `bind`. Without it, restarting the server can fail with `EADDRINUSE` while old connections sit in `TIME_WAIT`.

There's a hidden deadlock too. If a client sends a lot and never reads, the echo fills both socket buffers, and the server blocks in `send`. That's acceptable for one client at a time. A server for many clients needs non-blocking sockets, epoll and a queue of unsent bytes for each one, which is the next drill's subject.
