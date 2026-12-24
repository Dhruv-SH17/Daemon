The scheduler decides which thread runs on each core, and for how long. Its default choices suit a desktop or a web server. A trading system wants something different: one thread that never gives up its core. To arrange that, you need to know what the scheduler does and which settings really stop it.

This lesson builds on [Context switching](/learn/context-switching).

## The basic problem

Each core has a **run queue** of threads that are ready to run. The scheduler picks one, runs it for a **time slice**, and picks again. It also picks again when a thread blocks or a more important one wakes up. Taking the core from a thread that wanted to keep it is called **pre-emption**.

The oldest scheme is **round robin**: everybody gets the same slice in turn. The slice length is a trade. A short one lets each thread react sooner, and wastes more time on switches. A long one does the reverse.

## Normal threads: CFS, then EEVDF

By default, threads use the policy `SCHED_OTHER`. The aim is **fairness**: each thread gets a share of the CPU in proportion to its weight.

The weight comes from the **nice value**, from -20 (most) to 19 (least). Each step changes the weight by about 1.25 times.

To track fairness, each thread has a **virtual runtime**: the CPU time it has had, divided by its weight. A heavy thread's virtual time passes slowly.

**CFS**, used from 2007 until Linux 6.6, ran the thread with the smallest virtual runtime. That's fair, but it gives a thread no way to say "I need little time, but I need it soon".

**EEVDF** ("earliest eligible virtual deadline first") replaced it in 6.6. It uses two rules:

1. A thread is **eligible** if it hasn't had more than its fair share so far.
2. Among eligible threads, run the one with the earliest **virtual deadline**, which is its virtual runtime at the start of the slice plus the slice length divided by its weight.

A thread with a shorter slice gets an earlier deadline. So it runs sooner, but its total share stays the same. The default slice is about 3 ms on a machine with 8 or more cores. Since Linux 6.12, a thread can ask for its own, from 0.1 to 100 ms, with `sched_setattr`.

## Real-time and deadline threads

Other policies always go ahead of normal threads:

| Policy | Rule |
|---|---|
| `SCHED_DEADLINE` | The thread declares how much time it needs in each period. Goes first |
| `SCHED_FIFO` | Priority 1 to 99. Runs until it blocks, yields, or a higher priority arrives |
| `SCHED_RR` | As FIFO, with time slices between threads of equal priority |
| `SCHED_OTHER` | Fair sharing, as above |

A `SCHED_FIFO` thread that never blocks could starve everything else on its core, so Linux keeps a safety net. By default, real-time threads may use only 95% of each second. Before 6.12, the kernel simply **throttled** them for the last 50 ms, even if that left the core idle or busy with trivial work. Since 6.12, a "fair server" gives normal threads 50 ms of each second, but only if they're waiting to run and being starved.

On older kernels, writing -1 to `/proc/sys/kernel/sched_rt_runtime_us` turns the limit off. Think first. A spinning FIFO thread can then block kernel work that has to run on that core, and hang the machine.

## Keeping a core for yourself

Real-time priority doesn't stop interrupts, and pinning doesn't keep other threads away. These settings do, and each covers something different:

| Setting | What it stops |
|---|---|
| `sched_setaffinity` | Your thread moving away |
| `isolcpus=4-7`, or an isolated cpuset partition | The scheduler placing other threads there |
| `nohz_full=4-7` | The timer tick, while only one thread is runnable on the core |
| `rcu_nocbs=4-7` | Kernel clean-up callbacks (RCU). `nohz_full` implies this |
| `irqaffinity=0-3`, `/proc/irq/*` | Device interrupts |

`isolcpus` and the next three are boot parameters. A cpuset partition does the first part at run time.

There's a trap here. An isolated core is **outside load balancing**. If you allow four threads to run on cores 4 to 7 and leave it to the scheduler, they can all stay on one core while three sit idle. Pin each thread to a single core.

Even then, the isolation isn't perfect. TLB shootdowns still arrive, and so do system management interrupts from the firmware. Turning off hyper-threading, or leaving the sibling idle, is also common, since two hardware threads share one core's execution units.

## Pre-emption inside the kernel

If your thread wakes while another is inside a long system call on that core, can it take over at once? That depends on how the kernel was built. With full pre-emption it can, almost anywhere. The **PREEMPT_RT** option goes further and makes most of the kernel's own locks and interrupt handlers pre-emptible. It joined the mainline kernel in 6.12. It lowers the worst case and usually costs some throughput. A thread that spins on an isolated core and stays out of the kernel gains little from it.

## Priority inversion

Suppose a low-priority thread holds a lock that a high-priority one wants. A medium-priority thread that needs no lock pre-empts the low one. Now the high thread waits for the medium one, which is **priority inversion**. The usual cure is **priority inheritance**: the holder borrows the waiter's priority until it releases the lock. With pthreads, set the `PTHREAD_PRIO_INHERIT` protocol on the mutex. `std::mutex` doesn't do it.

## Common mistakes

- **Pinning without isolating**, and wondering who else is on the core.
- **Using `SCHED_FIFO` for a thread that spins**, on a core that the kernel still needs.
- **Expecting `nohz_full` to work with two runnable threads.** Sharing a core needs the tick.
- **Isolating core 0.** The boot core does housekeeping work. Leave it out.
- **Using `sched_yield` to wait politely.** For normal threads, it may return at once, or give the core away for milliseconds.

## In an interview

You may be asked how you'd set up a machine for a hot thread. Go through the table above, and say what each setting removes and what's left. If you're asked how Linux schedules, say "fair share by weight, and EEVDF decides the order", then explain eligible and deadline in one sentence each.

Worth being able to say: "Affinity keeps my thread on the core. Isolation keeps everybody else off it. I need both."
