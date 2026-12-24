Every quote you receive and every order you send crosses a network. To explain where the time goes, or why a packet didn't arrive, you need to know what's in a packet and who reads each part. This lesson starts from nothing.

## Packets and layers

A network doesn't carry "a message". It carries **packets**: blocks of bytes, usually up to about 1,500, each sent on its own. Each layer of software adds a **header** in front of the data, with the information that layer needs.

```
your data                                       [ "BUY 100 ..." ]
transport: UDP or TCP                   [ ports | "BUY 100 ..." ]
network:   IP                   [ addresses | ports | "BUY 100" ]
link:      Ethernet   [ MACs | addresses | ports | "BUY 100" | check ]
```

This is **encapsulation**. The receiver removes the layers from the outside in.

| Layer | Question it answers | Address | Read by |
|---|---|---|---|
| Link (Ethernet) | Which machine on this local network? | MAC address, 6 bytes | Switches, network cards |
| Network (IP) | Which machine in the world? | IP address, 4 bytes in version 4 | Routers |
| Transport (UDP, TCP) | Which program on that machine? | Port, 2 bytes | The operating system |
| Application | What does it mean? | | Your code |

UDP adds only ports, a length and a checksum. Packets may be lost, repeated or reordered. TCP adds reliability and order, at the cost of more state and more delay. The next two lessons cover them.

You may be asked about the seven-layer **OSI model**. It adds "session" and "presentation" between transport and application, and "physical" at the bottom. In practice people use the numbers: a "layer 2 switch" looks at MAC addresses, and a "layer 3 switch" also routes by IP address.

## One hop, then many

Suppose 10.1.2.5 sends to 10.1.2.9. The sender first asks: is that address on my own network? It compares the first bits, given by the **subnet**. `10.1.2.0/24` means that the first 24 bits identify the network, so 10.1.2.0 to 10.1.2.255 are all local.

- **Local:** the sender needs the other machine's MAC address. It broadcasts an **ARP** request, "who has 10.1.2.9?", and remembers the answer.
- **Not local:** it sends the frame to its **default gateway**, a router. The IP destination is still the final machine, but the MAC destination is the router.

So at each router the Ethernet header is replaced, while the IP addresses stay the same (unless a device does address translation). A router may know several routes that contain the destination. It picks the one with the **longest prefix**, because that's the most specific. The header's **TTL** field drops by 1 at each router, and the packet is discarded at 0, so a loop can't carry it for ever.

## What a packet costs

The largest payload that one Ethernet frame carries is the **MTU**, normally 1,500 bytes. Take off 20 bytes for the IP header and 8 for UDP, and 1,472 bytes are left for data. With TCP's 20-byte header it's 1,460. If an IP packet is larger than the MTU, it's split into fragments. Lose one fragment and the whole packet is lost, so market data protocols keep every packet within one frame.

On the wire, each frame also has 14 bytes of Ethernet header, a 4-byte check at the end, and 20 bytes of preamble and gap. That's 38 bytes of overhead. The smallest frame is 64 bytes, not counting the 20, and shorter ones are padded.

**Serialisation delay** is the time to push all the bits onto the wire: bits divided by link speed.

| Frame on the wire | 1 Gbit/s | 10 Gbit/s | 25 Gbit/s |
|---|---|---|---|
| 84 bytes (the smallest) | 672 ns | 67 ns | 27 ns |
| 1,538 bytes (the largest) | 12.3 µs | 1.23 µs | 0.49 µs |

**Propagation delay** is the time for a bit to travel: about 5 ns per metre in fibre, because light in glass moves at about two thirds of its speed in a vacuum. It depends on distance, not on size or link speed.

Total delay is the sum of serialisation, propagation, processing at each device, and queueing. Queueing is the one that varies.

## Reading a header in code

Header fields are **big-endian**: the most significant byte comes first. x86-64 is little-endian, so you must convert. Build the value from bytes, or `memcpy` and swap. Don't cast the buffer to a struct pointer: the data may be misaligned, and it breaks C++'s aliasing rules.

```cpp
std::uint16_t be16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] << 8 | p[1]);
}
```

Never trust a length you read. Check that it's at least the smallest valid value, and at most the number of bytes you really have.

The IP header's own length is a field too, since it can contain options. It's nearly always 20 bytes, which is why code that assumes 20 survives until the day it doesn't.

## Common mistakes

- **Mixing up bits and bytes.** Links are measured in bits per second, and packets in bytes. Multiply by 8.
- **Saying a faster link has lower latency.** It reduces serialisation. It does nothing for propagation.
- **Taking everything after the headers as data.** Short frames are padded, so use the length fields.
- **Forgetting the default route.** `0.0.0.0/0` matches everything, with the shortest possible prefix.

## In an interview

"What happens when you send a packet?" is a favourite, because you can go as deep as you like. Go in order: the system call, the TCP or UDP header, the IP header and routing decision, ARP if the MAC address isn't known, the Ethernet frame, the network card, the switches, then the same in reverse. Give a number where you can.

A sentence worth having ready: "A full frame takes about 1.2 microseconds to serialise at 10 gigabits, and light needs about 5 nanoseconds per metre of fibre, so inside a data centre size matters more, and between cities distance does."
