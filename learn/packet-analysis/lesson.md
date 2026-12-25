When two teams disagree about whose system is slow, a packet capture settles it. It shows what was really sent, and when. This lesson covers how to capture, how to read the output, and the ways a capture can mislead you. It assumes [TCP in depth](/learn/tcp-deep-dive) and [UDP and multicast](/learn/udp-and-multicast).

## Capturing with tcpdump

`tcpdump` asks the kernel for a copy of the packets that pass through a network interface.

```
tcpdump -i eth1 -nn -s 0 -w feed.pcap 'udp and dst host 239.1.1.1 and dst port 30001'
```

| Part | Meaning |
|---|---|
| `-i eth1` | Which interface. Name it: trading servers have several |
| `-nn` | Don't turn addresses and ports into names. Lookups are slow, and create traffic of their own |
| `-s 0` | Keep whole packets. `-s 96` keeps only the start, which saves space if you just need headers |
| `-w file` | Write raw packets to a file, rather than printing |
| `'...'` | A **capture filter**, which runs in the kernel, so unwanted packets cost little |

Read the file later with `tcpdump -nn -r feed.pcap`, or open it in Wireshark. Add `-X` to see the bytes. For nanosecond timestamps use `--time-stamp-precision=nano`, and `-J` lists the kinds of timestamp that the card offers.

At the end, `tcpdump` prints how many packets were "dropped by kernel". If that isn't zero, the gaps in your file may be your own. Write to a fast disk, and use a larger buffer with `-B`.

One trap with multicast: `tcpdump` doesn't join groups. If no program on the host has joined, the switch sends nothing, and the capture is empty.

## Reading TCP

Here's a client connecting and sending a 60-byte order:

```
09:30:00.000000 IP 10.1.2.5.41000 > 10.1.9.9.9001: Flags [S], seq 3000, win 64240, length 0
09:30:00.000210 IP 10.1.9.9.9001 > 10.1.2.5.41000: Flags [S.], seq 8000, ack 3001, win 65160, length 0
09:30:00.000225 IP 10.1.2.5.41000 > 10.1.9.9.9001: Flags [.], ack 1, win 502, length 0
09:30:00.000300 IP 10.1.2.5.41000 > 10.1.9.9.9001: Flags [P.], seq 1:61, ack 1, win 502, length 60
09:30:00.204400 IP 10.1.2.5.41000 > 10.1.9.9.9001: Flags [P.], seq 1:61, ack 1, win 502, length 60
09:30:00.204610 IP 10.1.9.9.9001 > 10.1.2.5.41000: Flags [.], ack 61, win 509, length 0
```

The letters are flags: `S` is SYN, `.` is ACK, `P` is push, `F` is FIN, `R` is reset. After the handshake, `tcpdump` prints sequence numbers relative to the start of the connection.

Now read it as a story:

- Lines 1 and 2 are 210 µs apart. Since the capture is on the client, that's the network's round trip plus very little else.
- Lines 4 and 5 have the **same sequence range**. That's a retransmission.
- The gap between them is 204 ms, so it was the retransmission timer, not fast retransmit. Nothing followed the order to cause duplicate ACKs.
- The ACK comes 210 µs after the second copy. So the first copy, or its ACK, was lost.

That's the whole method: find the gap in time, then ask who was waiting for whom.

| Pattern | Likely meaning |
|---|---|
| Same range twice, 200 ms or more apart | Loss, repaired by the timer |
| An ACK, then three duplicates of it, then a resend | Loss, repaired by fast retransmit |
| 40 ms before a lone ACK | Delayed ACK, often with Nagle on the other side |
| `win 0` | The receiver's program isn't reading |
| `R` in reply to `S` | Nothing is listening on that port |
| `S` repeated after 1 s, then more | No answer at all: a firewall, a wrong address or a dead host |

## Wireshark

Wireshark decodes hundreds of protocols, and marks these patterns for you. Its **display filters** are a different language from capture filters:

| Task | Capture filter (tcpdump) | Display filter (Wireshark) |
|---|---|---|
| One port | `udp port 30001` | `udp.port == 30001` |
| One host | `host 10.1.2.5` | `ip.addr == 10.1.2.5` |
| Resets | `tcp[tcpflags] & tcp-rst != 0` | `tcp.flags.reset == 1` |
| Retransmissions | Not possible | `tcp.analysis.retransmission` |

The last row shows the difference. A capture filter looks at one packet at a time. Wireshark can follow the whole connection. "Follow TCP Stream" puts the bytes of a conversation together, and `tshark` does the same work on the command line.

## Where you capture changes what you see

```
exchange ---- switch ---- [NIC | kernel | program]
               ^ tap            ^ tcpdump
```

`tcpdump` on the host has blind spots:

- **It stamps late.** By default the kernel stamps packets when it handles them, after any delay in the card or its interrupts.
- **It sees offloads.** The card may split large sends into segments (TSO), and the kernel may join received ones (GRO). So you can see "packets" of 20,000 bytes that never existed on the wire. Outgoing checksums can look wrong, because the card fills them in later.
- **It misses kernel bypass.** Those packets never pass through the kernel.
- **It costs time.** Each packet is copied, on the machine you're measuring.

For serious measurement, use a **tap** or a switch's **mirror port**, with a separate capture machine and hardware timestamps. A mirror port has a limit of its own: it copies both directions into one output, which can overflow during a burst. A passive tap doesn't.

## Checking a feed

For UDP, the capture can't mark lost packets, because UDP has no sequence numbers. The exchange's protocol does. Write a small program that reads the file, parses the headers, and checks the sequence numbers. The two drills here give you the parts.

Then compare: if the tap has the message and your program doesn't, it was lost on your host. `ethtool -S` shows whether the card dropped it. `nstat -az UdpRcvbufErrors` shows whether the socket's buffer overflowed.

## Common mistakes

- **Capturing at one end only.** You can't tell a lost packet from a lost ACK, or a slow network from a slow peer.
- **Comparing timestamps from two machines without checking their clocks.** See [Network hardware and time](/learn/network-hardware-and-time-sync).
- **Forgetting the VLAN tag.** A filter such as `udp port 30001` can miss tagged packets. Try `vlan and udp port 30001`.
- **Starting after the handshake.** The window scale is only sent then, so the window sizes will be wrong.

## In an interview

A typical question is "orders are sometimes slow: how do you find out why?" Give a method, not a guess: "I capture on both sides with synchronised clocks, pick one slow order, and follow it: when the tick arrived, when the order left, when the ACK came back. Then I know which segment of the path to look at."
