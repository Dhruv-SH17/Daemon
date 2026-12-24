With ordinary sockets, a packet can take longer to get from the network card to your code than to cross the building. Kernel bypass removes most of that time. You probably won't write a driver in an interview, but you should be able to follow a packet step by step and say what each step costs. This lesson assumes you've read [Socket programming](/learn/socket-programming).

## The ordinary path

The **network interface card**, or NIC, and its driver share a **descriptor ring** in ordinary memory. Each descriptor points to an empty buffer. When a packet arrives:

```
1. The NIC writes the packet into the next buffer (DMA), and marks the descriptor done
2. The NIC raises an interrupt
3. The CPU stops what it was doing, and the kernel schedules its receive code
4. The kernel wraps the packet in its own structure, and runs the IP and UDP or TCP code
5. It puts the data in your socket's buffer, and wakes your thread if it's asleep
6. Your thread runs, and recv() copies the bytes to your buffer
```

**DMA**, direct memory access, means that the card writes to memory without using the CPU. On modern Intel servers it can place the data straight into the last-level cache, a feature called DDIO.

The hardware part is quick. The rest adds up: an interrupt, a few thousand instructions of protocol code, a system call, a copy, and often a thread wake-up. On a well-tuned server that's a few microseconds in total. On an untuned one it's tens, with a long tail.

Now compare that with the arrival rate. A 10 Gbit/s link can deliver a minimum-size packet every 67 ns, which is about 200 cycles at 3 GHz. One system call per packet can use up most of that.

## Interrupts, and why cards delay them

An interrupt for every packet would overwhelm a CPU, so there are two defences:

- **NAPI**, in Linux: after the first interrupt, the kernel turns interrupts off for that queue, and polls the ring until it's empty.
- **Interrupt coalescing**, in the card: wait a few microseconds, or for several packets, before interrupting. That's good for throughput and bad for latency.

You can see and change the second with `ethtool -c` and `ethtool -C eth0 rx-usecs 0`. A default of tens of microseconds is one of the first things to look for on a slow server.

## Several queues: RSS

One core can't serve a fast card alone. So cards have several receive rings, and choose one by hashing the addresses and ports. This is **receive side scaling** (RSS). One connection always goes to the same queue, so its packets stay in order. But a single busy multicast stream also stays on one queue, so RSS doesn't help there. Cards also accept explicit **flow steering** rules, such as "this group and port go to queue 3".

If the driver doesn't return descriptors to the ring quickly enough, the card has nowhere to write, and drops packets. Your program and its socket counters never see them. Look at `ethtool -S`.

## Bypassing the kernel

The idea: map the rings and buffers into your own process, and **poll** them. There's no interrupt, no system call, no copy and no wake-up. A thread on its own core reads the next descriptor in a loop, and the packet is usually in cache a moment after it arrives.

| Approach | What you write | What you give up |
|---|---|---|
| Kernel sockets with busy polling | Ordinary socket code | Little, but the kernel's code still runs |
| **Onload** (Solarflare, now AMD) | Ordinary socket code. A library takes over the socket calls | Tied to supported cards |
| **ef_vi** (the same cards) | Raw Ethernet frames, through a small API | You handle the protocols yourself |
| **DPDK** | Raw frames, on many brands of card | The card normally leaves the kernel's control, and you bring your own TCP |
| **AF_XDP** (part of Linux) | Raw frames, through rings shared with the kernel | Some speed compared with the three above, though the driver stays in the kernel |
| **RDMA** | Reads and writes to another machine's memory | Both ends must support it |

Some detail on each:

- **Onload** runs a TCP/IP stack inside your process. You start your program with `onload ./app` and change no code. It's a common first step.
- **ef_vi** is for those who need the last few hundred nanoseconds. It suits UDP market data very well, because parsing the headers of a packet you expect is easy. AMD's figures for recent cards work out at a little under 1 µs for half a round trip, measured from program to program. That includes sending, the wire and receiving.
- **DPDK** came from telecoms and packet processing. It uses poll-mode drivers, huge pages, and batches ("bursts") of packets.
- **AF_XDP** gives you a memory area, called a UMEM, and four rings. You hand empty buffers to the kernel on the *fill* ring, and get packets on the *RX* ring. For sending there are the *TX* and *completion* rings. With a suitable driver it's zero-copy.
- **RDMA** (InfiniBand, or RoCE over Ethernet) lets one machine write into another's memory without involving the other's CPU. It's used inside a firm's own network. Exchanges speak TCP and UDP.

## Sending is just as important

To send, the program writes the frame and a descriptor, then tells the card with a write to a register, the **doorbell**. The card then fetches both across the PCIe bus, which takes hundreds of nanoseconds. Cards made for trading avoid the trip: the CPU pushes the frame straight to the card. Some can even start sending the frame before all of it has arrived. Solarflare calls this cut-through PIO, or **CTPIO**.

Another trick is to prepare the order in advance, headers and all, and only fill in the price and quantity when the signal comes.

## What you lose

- The kernel's firewall, statistics and `tcpdump` don't see the traffic. You need the vendor's tools, or capture on the network.
- Each polling thread uses 100% of a core, even when nothing happens.
- You're responsible for protocol details, such as ARP, IGMP and checksums, if you work with raw frames.
- A slow moment in your code now fills the card's ring, with no large socket buffer behind it.

Bypass also doesn't fix slow code. If your strategy takes 20 µs, saving 3 µs in the network path isn't the first job.

## Common mistakes

- **Saying that bypass is faster because "the kernel is slow".** Name the steps removed: interrupt, protocol code, system call, copy, wake-up.
- **Polling on a core that other things use.** The thread gets descheduled, and the ring overflows. Isolate the core.
- **Ignoring NUMA.** The card is attached to one socket. Run the polling thread there.
- **Tuning for the average.** Batching and coalescing improve throughput while they make individual packets later.

## In an interview

You may be asked "how would you cut the latency of this feed handler?" Go in order of cost: measure first, then busy polling, core isolation and interrupt settings, then Onload with no code change, then ef_vi or DPDK, and finally an FPGA.

Say what you trade: "I give up a core and the kernel's tools, and in return there are no interrupts, no system calls, and the packet goes from the card to my cache once."
