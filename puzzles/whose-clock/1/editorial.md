**Start with what you don't know.** A message sent at 100 and received at 130 looks as if it took 30. But the two numbers come from different clocks. Perhaps it took 5, and the receiver is 25 ahead. Perhaps it took 80, and the receiver is 50 behind. In general:

```
received - sent = time taken + how far the receiver is ahead
```

One equation, two unknowns. No averaging will separate them.

**Then find what is certain.** The time taken is never below zero. So the receiver is ahead by **at most** `received - sent`. That's all that one message says.

A message the other way says the same about the other machine: 0 is ahead of 1 by at most `received - sent`. Turn that round, and 1 is ahead of 0 by **at least** `sent - received`. In the example, the first message gives at most 30, and the second at least 10.

**Which messages matter?** Only the quickest in each direction, because the smallest difference is the tightest limit. So the constructor keeps two numbers. It takes O(messages), and `gap` is O(1).

**Can the range be made tighter?** No. Choose any gap inside it, and every message then has a time of zero or more, so the log could have happened that way. This is worth saying aloud: it shows that the answer is not just right, but the best there is.

**The edge cases**

- Nothing in one direction: no limit on that side. Returning 0, or a huge number, would be a claim that the log doesn't support.
- Lowest above highest: no gap fits, so the log is wrong. Perhaps a clock was changed during the day.
- Lowest equal to highest: one exact answer. It's only possible because a message can take no time.

**Why not take the middle?** The usual way to set a clock over a network (NTP) does that, assuming that both directions take equally long. That's a sensible guess, but it's a guess. The interviewer asked what the log can prove.

**Follow-up: the clocks run at slightly different speeds.** Then the gap changes during the day. Limit yourself to messages within a short window, or treat the speed as a second unknown: each message is then a line, and the allowed gaps and speeds form a region between lines.
