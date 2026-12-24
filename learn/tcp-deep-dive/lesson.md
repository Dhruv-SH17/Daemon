Most order entry sessions run over TCP. It promises that bytes arrive once, in order. The machinery behind that promise explains the strange delays you'll be asked about: 40 ms here, 200 ms there. This lesson assumes you know what IP packets and ports are. If not, read [The TCP/IP stack](/learn/tcp-ip-stack) first.

## Numbering the bytes

TCP carries a **stream of bytes**, not messages. It numbers every byte with a 32-bit **sequence number**. Each packet, called a **segment**, says which byte it starts at. The receiver replies with an **acknowledgement** (ACK): the number of the next byte it wants. ACKs are **cumulative**, so "ACK 5000" means that everything before 5000 has arrived.

Each side starts at a random number, and they swap these in the **three-way handshake**:

```
client                                server
  | -- SYN, seq=1000 ------------------> |
  | <------- SYN+ACK, seq=7000, ack=1001 |
  | -- ACK, ack=7001 ------------------> |
  | -- data, seq=1001 -----------------> |
```

SYN uses up one sequence number, so data starts at 1001. The client can send data after one **round trip time** (RTT). That's why trading systems connect well before the market opens.

The numbers wrap round after 2^32 bytes, which takes about 3.4 seconds at 10 Gbit/s. Compare them by subtracting and looking at the sign, never with `<`.

## Two limits on sending

A sender doesn't wait for each ACK. It may have a **window** of bytes in flight, limited by the smaller of two things:

- **Flow control** protects the *receiver*. Each ACK carries the free space in the receive buffer. If your program reads too slowly, that falls to zero and the sender stops. The field has 16 bits. A **window scale** option, agreed in the handshake, multiplies it.
- **Congestion control** protects the *network*. The sender keeps its own **congestion window**, `cwnd`, and adjusts it by watching for loss.

To keep a link full you need a whole **bandwidth-delay product** in flight: bandwidth multiplied by RTT. For 10 Gbit/s and 1 ms, that's 1.25 MB. With a smaller window, the throughput is at most the window divided by the RTT, however fast the link is.

## Congestion control

A new connection doesn't know what the network can take, so it begins with **slow start**. The window starts at about 10 segments on Linux, and doubles every RTT. After a threshold, `ssthresh`, growth is slower: about one segment per RTT in the classic algorithm, called Reno. This is **congestion avoidance**. On loss, the window shrinks.

Linux uses **CUBIC** by default, which grows according to the time since the last loss. The ideas are the same.

After an idle period, Linux also shrinks the window again. A session that's quiet and then sends a burst can be limited by this. The setting is `net.ipv4.tcp_slow_start_after_idle`.

## Noticing a loss

- **Duplicate ACKs.** If segment 3 is lost and 4, 5 and 6 arrive, the receiver acknowledges the same number each time. After three duplicates, the sender retransmits at once: **fast retransmit**. That costs about one RTT. With **selective acknowledgements** (SACK), the receiver also lists which later ranges it has.
- **Timeout.** If nothing comes back, the sender waits for the **retransmission timeout** (RTO), which is based on the measured RTT and how much it varies. Linux never goes below 200 ms by default, and doubles it after each failure.

The last segment of a burst is the worst one to lose, because nothing follows it to cause duplicate ACKs. An order is often a single small segment, which is exactly that case.

While a gap is open, later bytes wait in the receiver's kernel. Your program can't have them, even though they've arrived. This is **head-of-line blocking**, and it's one reason why market data doesn't use TCP.

## Nagle and delayed ACKs

Two old optimisations interact badly:

- **Nagle's algorithm** (sender): while any data is unacknowledged, hold back small segments.
- **Delayed ACK** (receiver): wait a little before acknowledging, in case there's a reply to attach it to. On Linux it's at least 40 ms.

Write a message in two small pieces, and the second waits for an ACK that the receiver is delaying. In a test on Linux over loopback, a message sent as two writes and answered with one byte took 44 ms each time. With `TCP_NODELAY`, which turns Nagle off, it took about 0.2 ms.

Set `TCP_NODELAY` on every latency-sensitive connection, and still send each message with one call.

## Closing

Each direction closes separately. A side that has finished sends **FIN**, which the other acknowledges. The side that closes *first* then stays in **TIME_WAIT**, for 60 seconds on Linux. There are two reasons: its final ACK may be lost and need repeating, and old segments must die out before the same ports are used again.

- A server that closed connections first and then restarts can fail to `bind`, with "Address already in use". Set `SO_REUSEADDR` before `bind`.
- A client that opens and closes many short connections to one server can run out of ports. Reuse connections instead.

**CLOSE_WAIT** is different. It means the other side has closed and *your* program hasn't called `close`. Many of those is a bug in your code.

**RST** ends a connection at once. You see it when connecting to a port with no listener, or sending to a program that has gone.

## Common mistakes

- **Treating one `recv` as one message.** TCP keeps no boundaries. Add a length prefix.
- **Believing that a successful `send` means delivery.** The bytes are only in your kernel's buffer.
- **Assuming that you'd notice a dead peer.** If the other machine loses power, an idle connection looks healthy for ever. Send heartbeats in your own protocol.
- **Calling TIME_WAIT a leak.** It's normal, on the side that closed first.

## In an interview

Expect "TCP or UDP, and why?", "walk me through the handshake", and a puzzle about a mysterious 40 ms or 200 ms. Name the mechanism behind the number: 40 ms suggests a delayed ACK, and 200 ms suggests a retransmission timeout.

A good summary: "Flow control protects the receiver and congestion control protects the network. The sender uses the smaller window."
