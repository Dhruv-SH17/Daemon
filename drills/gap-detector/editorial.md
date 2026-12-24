Treat the packet as the range `[first, first + count)` and compare it with `next_`. The overlap is `next_ - first`, but never more than `count`. Taking the maximum at the end protects you from old packets, which are normal: every packet arrives twice when you listen to two lines.

Heartbeats fall out of the same arithmetic. Ending the function early when `count` is 0 is a tempting shortcut, but it loses the only sign that the last message before a quiet period went missing.

**Say it aloud:** "Sequence numbers are per message, not per packet, so a packet can be partly old. I skip the old part and apply the rest."
