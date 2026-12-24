Find the CPU's column from the header, parse each snapshot into a map keyed by label, then compare. Using the CPU number as the column number works on most machines, and goes wrong silently as soon as one CPU is offline.

This is a real diagnostic. Take two snapshots around a latency spike on a core that should be quiet:

- `LOC` climbing by hundreds or a thousand a second means that the periodic tick is still on: `nohz_full` isn't working.
- `RES` (rescheduling) means that other cores are waking threads here.
- `TLB` means that another thread in your process is changing memory mappings.
- A numbered line for a network queue means that its affinity mask still includes this core.

**Say it aloud:** "Before I guess at jitter, I diff `/proc/interrupts` and `/proc/softirqs` for that core."
