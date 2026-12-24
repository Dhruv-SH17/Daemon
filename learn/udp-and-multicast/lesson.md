Exchanges publish most fast market data by UDP multicast. One packet leaves the exchange, and the network delivers copies to every subscriber at almost the same moment. In return, the receiver has to deal with everything that TCP would have handled. This lesson assumes you know the layers of a packet from [The TCP/IP stack](/learn/tcp-ip-stack).

## What UDP gives you

UDP's header is 8 bytes: two ports, a length and a checksum. There's no connection, no ordering, no retransmission and no flow control. What it keeps, and TCP doesn't, is **message boundaries**: one `sendto` gives one `recvfrom`, or none.

That suits market data, for three reasons:

- A late price is often useless, so waiting for a retransmission may be worse than moving on.
- One lost packet doesn't hold back the ones after it.
- It works with multicast. TCP can't, because each connection is a private conversation between two machines.

## Three ways to send

| | Copies the sender makes | Who receives |
|---|---|---|
| Unicast | One per receiver | One machine |
| Broadcast | One | Every machine on the local network |
| Multicast | One | Machines that asked for it |

A multicast **group** is an IPv4 address from 224.0.0.0 to 239.255.255.255. It names a stream, not a machine. The sender sends to the group without knowing who listens.

## Joining a group: IGMP

A receiver tells its kernel to join. The kernel then sends an **IGMP** membership report, which means "I want this group". Routers use these to decide where the stream has to go.

A plain switch would copy multicast to every port. With **IGMP snooping**, it listens to those reports, and forwards each group only to the ports that asked. A device on the network, called the **querier**, regularly asks who's still interested. If there's no querier, switches forget the memberships, and a feed that worked can stop after a few minutes. That's a classic fault.

Joining looks like this:

```cpp
int fd = socket(AF_INET, SOCK_DGRAM, 0);
sockaddr_in a{};
a.sin_family = AF_INET;
a.sin_port = htons(30001);
inet_pton(AF_INET, "239.1.1.1", &a.sin_addr);       // bind to the group itself
bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a);

ip_mreq m{};
inet_pton(AF_INET, "239.1.1.1", &m.imr_multiaddr);
inet_pton(AF_INET, "10.1.2.5", &m.imr_interface);   // which network card to join on
setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &m, sizeof m);
```

Two details matter. Trading servers have several network cards, so always name the interface: otherwise the kernel picks one from the routing table. And on Linux, a socket bound to `INADDR_ANY` gets packets for any group that *anyone* on the host has joined, if the port matches. Binding to the group's address avoids that.

IGMP version 3 also lets a receiver name the source it wants. This is **source-specific multicast**.

On Ethernet, a group maps to a MAC address that keeps only the low 23 bits, so 32 groups share each address. Filters that use only the MAC address can let through a stream you didn't want.

## Living with loss

Where do packets get lost? Rarely on the wire. Usually it's a queue that overflowed: in a switch, in the network card's ring, or in the socket buffer because your program was slow.

That last one is easy to underestimate. Linux's default receive buffer is often 212,992 bytes, but the kernel also counts its own overhead per packet. In a test on Linux 6.18, it held only 221 packets of 100 bytes, and also only 221 packets of 20 bytes. At 1 million packets per second, that covers a pause of about 0.2 ms. Ask for more with `SO_RCVBUF`, and raise `net.core.rmem_max`, which limits it.

Exchange protocols give you the tools to recover:

1. **Sequence numbers.** Each packet has the number of its first message, and a count. A jump means a loss.
2. **Heartbeats.** When the feed is quiet, they repeat the next number, so that you notice if the *last* packet was lost.
3. **A and B lines.** The same data is sent on two groups, over separate equipment. Take whichever copy comes first, and drop the other. This is **line arbitration**. It repairs most losses, and also gives you the faster line for each packet.
4. **Retransmission.** You send a request for a range: a **NAK**, or negative acknowledgement. The answer comes over a separate channel.
5. **Snapshots.** For a large gap or a late start, load the full state of the book, then apply the buffered updates that come after it.

Why not acknowledge every packet, as TCP does? With thousands of receivers, the replies would swamp the sender. With NAKs, a healthy receiver says nothing.

When you see a gap, hold the later messages, mark the book as stale, and wait briefly for the other line. A gap may only be reordering. If you ask for a retransmission at once, you create traffic just when the network is busiest.

## Common mistakes

- **Reading too slowly.** The kernel drops packets silently. Check the drop counters: `nstat -az UdpRcvbufErrors`, or the `drops` column in `/proc/net/udp`.
- **Doing the work in the receive thread.** Read quickly, then pass the packet to another thread, or make sure your worst case beats the burst.
- **Forgetting the TTL.** Multicast is sent with a TTL of 1 by default on Linux, so it doesn't pass the first router until you set `IP_MULTICAST_TTL`.
- **Treating A and B as two feeds.** They're one feed with two chances to arrive.
- **Passing a buffer that's too small to `recvfrom`.** The rest of that datagram is thrown away.

## In an interview

The usual question is "why UDP for market data and TCP for orders?" Market data has one sender and many receivers, and the newest value matters most. Orders are a conversation between two parties, where each message must arrive exactly once, in order.

Then expect "you see sequence 100, then 102: what do you do?" Say: "I buffer 102, mark the book stale, and give the B line a short time to fill the gap. If it doesn't, I request 101, and if the gap is too large I rebuild from a snapshot."
