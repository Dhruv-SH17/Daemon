"Write a TCP server" is a common practical question, and the code is short. What separates candidates is what they do with the return values. This lesson assumes you know what TCP and UDP promise, from [TCP in depth](/learn/tcp-deep-dive) and [UDP and multicast](/learn/udp-and-multicast).

## A socket is a file descriptor

A **socket** is one end of a conversation. The kernel gives you a small number for it, a file descriptor, and you must `close` it exactly once. Each TCP socket has two buffers in the kernel: one for bytes waiting to go out, and one for bytes that have arrived.

`send` copies your bytes into the first. `recv` copies bytes out of the second. The kernel moves data between those buffers and the network on its own schedule. Most surprises come from forgetting this.

## The calls, in order

```
server                         client
socket()                       socket()
bind(address, port)
listen()
accept()   <--- handshake ---  connect()
recv()     <------ data -----  send()
send()     ------- data ---->  recv()
close()                        close()
```

- `bind` chooses the local address and port. Port 0 means "any free one", and `getsockname` tells you which you got.
- `listen` marks the socket as accepting connections. It never carries data itself.
- `accept` returns a **new** descriptor for each client. The kernel completes handshakes before you call it, and queues the finished connections. The `listen` argument limits that queue.
- `connect` starts the handshake, and by default waits for it.

Ports and IPv4 addresses inside `sockaddr_in` are big-endian. Use `htons` and `htonl` on the way in, `ntohs` and `ntohl` on the way out. If a server appears on port 36895 rather than 8080, someone forgot.

UDP needs no `listen`, `accept` or `connect`: just `bind`, then `recvfrom` and `sendto`.

## What the return values mean

For `recv` on a TCP socket:

| Result | Meaning | What to do |
|---|---|---|
| Above 0 | That many bytes, perhaps fewer than you asked for | Add them to your buffer, and look for complete messages |
| 0 | The peer has finished sending | Finish up and `close` |
| -1, `EINTR` | A signal interrupted the call | Call it again |
| -1, `EAGAIN` | Non-blocking, and nothing is there now | Go and wait |
| -1, other | The connection has failed, such as `ECONNRESET` | `close` |

`send` can also take **fewer bytes than you gave it**. On a blocking socket this is rare, but a signal can cause it. On a non-blocking socket it's normal: the send buffer was nearly full. Always loop, or keep the rest for later.

If the peer has closed the connection, your first `send` usually still succeeds, and the peer's machine answers with a reset. A later `send` raises the signal **SIGPIPE**, which kills your process by default. Pass `MSG_NOSIGNAL` to get the error `EPIPE` instead.

## Finding the messages

TCP doesn't keep message boundaries. Two sends can arrive in one `recv`, and one send can arrive in two. So protocols add **framing**: usually a length in front of each message. Read until you have the length, then until you have that many bytes. Check the length against a maximum before you use it.

## Blocking and non-blocking

By default a call **blocks**: the thread sleeps until something can happen. That's simple, but one thread can then serve only one connection.

With `O_NONBLOCK`, calls return at once, and `EAGAIN` means "not now". You then need a way to wait for many sockets together. That's what `poll` and `epoll` do. See [I/O models and epoll](/learn/io-models-and-epoll), and the [frame reader problem](/problems/epoll-reader).

Two cases need care:

- **Connecting.** `connect` fails with `EINPROGRESS`, which means it has started. Wait until the socket is writable, then read `SO_ERROR` with `getsockopt`. Writable only means *finished*: a refused connection is writable too.
- **Sending.** On `EAGAIN`, keep the unsent bytes, and wait until the socket is writable. Until they've gone, new messages must queue behind them.

The lowest latency comes from **busy polling**: call `recv` on a non-blocking socket in a tight loop, on a core of its own. It uses 100% of that core, but avoids the few microseconds it takes to wake a sleeping thread.

## Options worth knowing

| Option | Effect |
|---|---|
| `TCP_NODELAY` | Turns off Nagle's algorithm, so small messages go at once |
| `SO_REUSEADDR` | Lets a restarted server `bind` while old connections are in TIME_WAIT |
| `SO_RCVBUF`, `SO_SNDBUF` | Buffer sizes. Linux doubles the value you give, to allow for its own overhead |
| `SO_REUSEPORT` | Several sockets share a port, and the kernel spreads the load |
| `TCP_QUICKACK` | Sends ACKs without delay. Linux may turn it off again by itself |
| `SO_BUSY_POLL` | Polls the network card's queue for a while before sleeping |
| `SO_TIMESTAMPING` | Reports when packets arrived, from the network card if it can |
| `TCP_USER_TIMEOUT` | How long sent data may stay unacknowledged before the connection fails |

For setting `SO_RCVBUF` on TCP, note that it switches off Linux's automatic tuning of that buffer. It's often better to leave it alone, except for UDP.

## Common mistakes

- **Ignoring how many bytes were sent.** It works until the peer slows down.
- **Treating 0 from `recv` as "no data yet".** The loop then spins for ever on a closed connection.
- **Two small writes for a header and a body.** Put them in one buffer, or use `writev`.
- **Leaking the accepted descriptor on an error path.** Wrap it in an [RAII type](/problems/raii-fd).
- **Blocking in `send` while the peer blocks in `send` to you.** Both buffers fill, and neither side reads: a deadlock across a network.
- **No heartbeat.** A peer that loses power sends nothing, so `recv` waits for ever.

## In an interview

Practise writing the server's `socket`, `bind`, `listen`, `accept` sequence until you don't have to think. While writing the loop, say what each return value means before you're asked. That's what the question is really testing.

A sentence to remember: "`send` returning success means the kernel has my bytes, not that the peer has them. If I need to know, the protocol needs a reply."
