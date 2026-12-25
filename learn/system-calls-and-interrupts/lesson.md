Your code runs in **user mode**, where it can't touch devices or other processes' memory. The kernel runs in a privileged mode. There are two ways in: your code asks, or the hardware interrupts. Both take time away from your thread, and in low-latency work you need to account for every one.

## A system call

When you call `read`, libc puts the call's number in the `rax` register and the arguments in others, then runs the `syscall` instruction. The processor switches to privileged mode and jumps to the kernel's entry point. The kernel:

1. switches to its own stack and saves your registers
2. looks up the number in a table and calls the function
3. puts the result in `rax`, and returns to user mode.

An error comes back as a small negative number, such as `-EBADF`. libc turns that into -1 and sets `errno`. The kernel itself knows nothing about `errno`.

## What it costs

A call that does almost nothing, such as `getppid`, takes roughly 50 to 200 ns. It took about 110 ns on a Zen 5 laptop in WSL. An ordinary function call takes 1 or 2 ns.

Part of that is protection against attacks such as Meltdown and Spectre. On affected processors, the kernel uses separate page tables for user mode and changes them on every entry and exit.

Then comes the work itself, which may be anything from copying 8 bytes to waiting for a disk. So the usual advice is:

- **Batch**: one `write` of 4 KiB, not 400 writes of 10 bytes. `writev`, `recvmmsg` and io_uring exist for this.
- **Move calls off the hot path**: allocate, open files and create threads at start-up.
- **Bypass**: map the network card's queues into your process, and the kernel isn't involved at all.

`strace -c ./program` counts the calls that a program makes. It slows the program a lot, so use it to count, not to time.

## The vDSO

Some "system calls" never enter the kernel. The kernel maps a small shared library into every process, called the **vDSO** (virtual dynamic shared object), beside a page of data that it keeps up to date. `clock_gettime` reads the processor's time-stamp counter, scales it with figures from that page, and returns. All of it happens in user mode.

On the same laptop, `clock_gettime(CLOCK_MONOTONIC)` took 17 ns, and 143 ns when forced through a real system call. That's why you can afford a timestamp on every message.

On x86-64 the vDSO covers `clock_gettime`, `gettimeofday`, `time`, `clock_getres` and `getcpu`, and `getrandom` since Linux 6.11. Two things to know:

- `strace` doesn't show these calls, because no system call happens.
- If the kernel decides that the time-stamp counter is unreliable, it uses a slower clock, and the vDSO falls back to a **real system call**. Check that `/sys/devices/system/clocksource/clocksource0/current_clocksource` says `tsc`. Timestamps that suddenly cost ten times more are often this.

## Interrupts

An **interrupt** is a signal from hardware that makes a core stop, run a kernel function, and then carry on. Your thread doesn't notice, except that some time is missing. Sources include:

- devices, such as a network card with new packets
- the **timer tick**, 100 to 1,000 times a second depending on how the kernel was built
- other cores, which send **inter-processor interrupts** (IPIs) to ask for a wake-up or a TLB flush.

**Exceptions** use the same mechanism, but your own instruction causes them. A page fault is the most common one.

## Hard and soft interrupts

While a core handles a hardware interrupt, others may have to wait, so the handler must be short. Linux splits the work:

- The **hard interrupt** handler does the minimum: it tells the device "seen", and marks some work as pending.
- A **softirq** does the rest, just after the hard interrupt, with interrupts turned back on.

Receiving a packet works like this. The network card interrupts. The handler schedules the `NET_RX` softirq. The softirq takes packets from the card's ring, runs them through the IP and TCP or UDP code, and places them in the socket's buffer. Then it wakes the thread that is blocked in `recv`.

Under load, softirqs could take a core over completely. So after about 2 ms or 10 rounds, the kernel hands what remains to a normal thread, `ksoftirqd/N`, which competes for the core like any other. If that thread is busy, packet processing is overloading the core.

## TLB shootdowns

This one surprises people. When a thread calls `munmap`, every other core that is running a thread of the **same process** may hold outdated address translations. The kernel sends each of them an interrupt so that it drops them. So one thread that frees a large buffer can disturb your hot thread on an isolated core, although that thread did nothing. `mprotect`, `madvise` and some huge page work do the same. (Recent AMD server processors can broadcast the flush in hardware, and Linux 6.15 and later can use that in place of the interrupts.)

## Finding out what hit your core

`/proc/interrupts` has a row for each source and a column for each CPU. `/proc/softirqs` does the same for softirqs. Take two snapshots and compare them:

| Row | Means |
|---|---|
| A number | A device. Move it with `/proc/irq/<n>/smp_affinity_list` |
| `LOC` | The timer tick |
| `RES` | Another core woke a thread here |
| `TLB` | A TLB shootdown |
| `CAL` | Another core asked for a function to run here |

## Common mistakes

- **Assuming that `clock_gettime` is a system call**, or that it never is.
- **Ignoring other threads in your process.** Their `munmap` is your interrupt.
- **Leaving `irqbalance` running without checking it.** Current versions skip cores listed in `isolcpus` or `nohz_full`. If you keep a core free in another way, such as pinning alone, it can still move device interrupts there. Exclude the core with `IRQBALANCE_BANNED_CPULIST`, or turn `irqbalance` off.

## In an interview

A typical question is "what happens when a packet arrives?" or "why did my isolated thread lose 5 microseconds?" Go through the possible sources in order: interrupts, the tick, softirqs, IPIs, page faults. Then say how you'd tell them apart.

Worth being able to say: "I'd diff `/proc/interrupts` for that core first. If the `TLB` row is moving, another thread in my process is changing mappings."
