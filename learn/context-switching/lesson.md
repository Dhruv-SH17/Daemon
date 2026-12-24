A context switch costs a few microseconds, and much of that is hidden. In a system that must react within a microsecond or two, a single switch at the wrong moment uses up the whole budget. That's why hot threads are pinned to their own cores and never block.

## What happens

A **context switch** is the kernel stopping one thread on a core and starting another. The steps are:

1. The core enters the kernel, through a system call or an interrupt.
2. The scheduler picks the next thread.
3. The kernel saves the old thread's registers and loads the new one's.
4. If the new thread belongs to **another process**, the kernel changes the page tables as well.
5. The core returns to user mode, in the new thread.

Entering the kernel isn't a context switch by itself. An ordinary system call does steps 1 and 5, and stays in the same thread. It costs around a tenth of a microsecond.

## Voluntary and involuntary

- **Voluntary**: the thread has to wait. It blocked on a lock, a read, or a sleep.
- **Involuntary**: the scheduler took the core away, because the time slice ended or a more important thread woke up.

The kernel counts both for each thread:

```
$ grep ctxt /proc/<pid>/task/<tid>/status
voluntary_ctxt_switches:        12
nonvoluntary_ctxt_switches:     3
```

This is the first place to look when a thread has unexplained gaps. A hot thread should show almost no change in either. Voluntary switches mean that your code blocks somewhere. Involuntary ones mean that you're sharing the core.

## What it costs

**The direct cost** is the kernel's own work: about 1 to 2 microseconds on a modern server. For scale, passing one byte through a pipe between two processes on the same core took about 2.4 microseconds on a Zen 5 laptop in WSL. That includes two system calls and one switch.

**The indirect cost** is often larger. The new thread finds caches, branch predictors and the TLB full of somebody else's data. It then runs slowly for a while, as it misses in cache again and again. Reloading a 1 MiB working set from memory takes tens of microseconds. No tool shows this as "context switch time". It just looks like slow code.

**The wake-up delay** is the time from "the data has arrived" to "the thread is running". If the thread sleeps on an idle core, the other core has to send an interrupt, and the sleeping core has to leave its power-saving state. A deep state can take tens of microseconds or more to leave.

## Threads and processes

A switch between two threads of the **same process** keeps the page tables, so the TLB stays valid. The TLB is the cache of address translations, explained in [Virtual memory in hardware](/learn/virtual-memory-hardware).

A switch between **processes** changes the page tables. That used to mean emptying the TLB. Modern x86-64 processors tag entries with a process-context identifier (PCID), so entries can survive, although the new process still has to compete for space.

So the common claim that "thread switches are cheap and process switches are expensive" is only partly true. The direct costs are close. The difference lies in how much cached state is still useful.

## Blocking or spinning

A thread that waits has two options:

| | Block | Spin |
|---|---|---|
| How | Sleep in the kernel until woken | Read a variable again and again |
| Reaction time | Microseconds | Around 100 ns |
| CPU used while waiting | None | A whole core |
| Suits | Long or unpredictable waits | Very short waits, with a core to spare |

Many locks combine them: spin for about as long as a switch would cost, then block. If the wait turns out to be short, you avoid the switch. If it's long, you've wasted no more than twice the best possible time.

Spinning only works if the thread you're waiting for is **running on another core**. With more spinning threads than cores, a spinner can use up its whole time slice waiting for a thread that can't run because of it.

## Avoiding switches

- **Pin** each hot thread to one core with `sched_setaffinity` or `pthread_setaffinity_np`. Then it can't be moved away from its warm caches.
- **Keep others off** that core. Pinning doesn't do this: see [CPU scheduling](/learn/cpu-scheduling).
- **Don't block** on the hot path. That means no locks that others hold for long, no file writes, and no allocation that could reach the kernel.
- **Hand slow work over** to another thread through a lock-free queue.
- **Don't create more busy threads than cores.**

## Common mistakes

- **Calling every system call a context switch.** Most return to the same thread.
- **Believing that pinning gives you the core.** It restricts your thread and nobody else's.
- **Pinning by core number without checking the layout.** Two "CPUs" may be two hardware threads of one core, which share its caches and execution units. `lscpu -e` shows which is which.
- **Measuring only the direct cost.** The cold caches afterwards usually matter more.

## In an interview

You'll be asked to walk through a switch and to estimate its cost. Give the direct figure, then bring up the cache effects yourself, because that's what separates people who have measured it. Then say how you'd avoid it.

Worth being able to say: "The switch itself is a microsecond or two, but the thread also comes back to cold caches. So on the hot path I pin, I isolate the core, and I spin rather than block."
