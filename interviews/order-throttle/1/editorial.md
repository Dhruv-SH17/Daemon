Two queues: what's waiting, and when the recent messages went. `next` drops the times that no longer count, and sends if there's room.

**The trap** is a counter that starts again every second. With a limit of 100, it lets through 100 messages at 0.99 s and 100 more at 1.00 s. The exchange looks at any stretch of one second, sees 200, and disconnects you.

A token bucket is another common answer. It needs only two numbers, but it allows a burst and then a steady rate, which can also exceed a strict sliding limit. Use it when the exchange describes its limit that way.

`sent_` never holds more than `limit` times, so a ring buffer of that size would avoid allocating.
