An `eventfd` is a counter with a descriptor. It does the job of the older "self-pipe", with one descriptor in place of two, and it can't fill up in practice.

The usual pattern puts it beside a queue:

1. A producer pushes work, **then** calls `notify`.
2. The loop wakes, calls `consume`, **then** empties the queue.

With the last two steps swapped, a push that lands between "the queue is empty" and `consume` loses its wake-up.

Each `notify` is a system call, so a busy producer should skip it when it knows that the loop is awake.

**Say it aloud:** "I clear the notification before I drain the queue, so a push in between causes one extra wake-up and not a lost one."
