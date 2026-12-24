Write the two equations and the rest follows:

```
t2 - t1 = out  + offset
t4 - t3 = back - offset
```

Subtract to get `2 * offset + (out - back)`. The term `out - back` can't be measured by this exchange. It has to be assumed to be zero, or known in advance. So **an asymmetry of X causes an error of X / 2**, however often you repeat the measurement. This is the most important sentence in the topic.

Queues are the usual cause. A Sync message stuck behind a burst for 10 µs looks like a clock error of 5 µs. There are two defences:

- **Pick the quickest exchange** from a recent window, as `best_offset_ns` does. Queueing only ever adds delay.
- **Switches that understand PTP.** A boundary clock keeps its own time and passes it on. A transparent clock measures how long each message waited inside, and records it in the message so the slave can subtract it.

`(t2 + t3 - t1 - t4) / 2` is the same formula. Subtracting in pairs keeps the numbers small, so overflow never needs thinking about.
