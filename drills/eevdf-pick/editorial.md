Two rules do two different jobs:

- **Eligibility gives fairness.** A task that's ahead of the average must wait for the others to catch up.
- **The deadline gives latency.** A task that asks for a shorter slice gets an earlier deadline, so it runs sooner and more often, without a larger share of the CPU.

CFS, the scheduler before it, simply ran the task with the smallest `vruntime`. It had no way to express "I need little time, but soon".

The arithmetic here follows the kernel's. It also keeps `vruntime` relative to a base, and compares products rather than dividing. The kernel then stores tasks in a red-black tree sorted by deadline, where each node knows the smallest `vruntime` below it, so a pick takes O(log n).

**Say it aloud:** "Eligible means it's owed CPU time. Among those, the earliest virtual deadline wins."
