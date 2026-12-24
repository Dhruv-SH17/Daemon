"Design a system that does X" is vague on purpose. The interviewer wants to see how you turn it into something precise, and whether your choices have reasons. A method keeps you from freezing, or from drawing boxes before you know what they're for.

## Six steps

For a 45-minute round:

| Step | Minutes | Result |
|---|---|---|
| 1. Requirements | 5 | What it does, what it doesn't, and the few numbers that matter |
| 2. Estimates | 3 | Messages a second, bytes, storage, time budget |
| 3. Interface and data | 5 | The messages or calls, and what's stored |
| 4. High-level design | 10 | Four to seven boxes, and one request traced through them |
| 5. Depth | 15 | The one or two hardest parts, in detail |
| 6. Failure and operation | 7 | What breaks, how you notice, how you recover |

Say the plan out loud at the start. If the interviewer wants to go elsewhere, follow them.

## 1. Requirements

Ask about **behaviour** first: who uses it, and what are the three main operations? Then ask about **qualities**:

- **Scale.** How many users, messages, symbols? What's the peak, not the average?
- **Latency.** Is it a target for the median or for p99.9? Is it microseconds or seconds? This alone changes the whole design.
- **Loss.** Can any message be lost? For quotes, perhaps. For orders, never.
- **Order.** Does it matter overall, or only for each symbol or account?
- **Availability.** What happens if it's down for a minute?

Write down what you **won't** do. "I'll leave out authentication, unless you'd like it" saves time and shows control.

## 2. Estimates

Rough sums catch impossible designs early. Round hard. A day is about 100,000 seconds.

Say a feed peaks at 2 million messages a second, 50 bytes each:

- **Bandwidth:** 100 MB/s, or 0.8 Gbit/s. One 10 Gbit link is plenty.
- **CPU:** one core gets 500 ns for each message. That's tight for one thread, if each message costs several cache misses. Plan to split by symbol.
- **Storage:** if the average is a tenth of the peak, that's 10 MB/s. Over a 6.5-hour day (23,400 seconds), it's about 234 GB before compression.

Useful approximate figures:

| Operation | Time |
|---|---|
| L1 hit | 1 ns |
| Main memory | 80 to 100 ns |
| A system call | 100 ns to 1 µs |
| `fsync` on a data-centre SSD | tens of µs or more |
| Round trip inside a data centre | 50 to 500 µs through the kernel |
| Round trip between London and New York | 60 to 75 ms |

## 3 and 4. Interface, data, then boxes

Write two or three messages with their fields. This settles arguments before they start. An id on every request makes retries safe, and a sequence number on every update makes gaps visible.

Then draw the simplest design that meets the requirements, and **trace one request** through it, with a time for each step. That proves the design works and shows where the time goes.

Start with one machine. Add a second when a number or a failure requires it, and say which.

## 5. Depth

Pick the hardest part, or ask which one they'd like. These building blocks come up again and again:

- **A queue** between a fast producer and a slow consumer. Always say what happens when it's **full**: block, drop, conflate or disconnect. An unbounded queue only delays the failure, and hides it as latency.
- **Sharding** by a key that keeps related work together. Ask what happens to the busiest key.
- **A cache** in front of slow reads. Say when an entry becomes out of date.
- **Rate limiting** at the edge, such as a token bucket, so that one client can't overload everyone.
- **Idempotent requests**, so that a client can retry after a timeout.
- **Snapshot plus deltas**, so that a new or recovering consumer can catch up.

For each choice, name the alternative and why you rejected it. That's what "discuss the trade-offs" means.

## 6. Failure and operation

Go through your drawing and ask about each box and each arrow: what if it's slow, what if it dies, what if it comes back?

- **Overload.** Shed the least important work first. When every client retries at once, a short failure becomes a long one. Make them wait longer each time, with some randomness.
- **Failover.** Who decides that the primary is dead, and what stops two primaries?
- **Observation.** Name three measurements you'd put on a screen: for example p99.9 latency, queue depth and gaps in sequence numbers.
- **Release.** How would you deploy a new version, and go back if it's bad?

## Common mistakes

- **Starting with products.** "I'd use Kafka and Redis" isn't a design. Say what you need from a component, then name one that has it.
- **Designing for a billion users** when the question had a thousand.
- **Talking for ten minutes without a pause.** Check in: "does this match what you had in mind?".
- **No numbers.** Without them, there's no reason to prefer one design to another.
- **Defending a mistake.** If the interviewer points at a problem, they're usually offering you a way forward.

## In an interview

Good opening words are: "Let me check what we need first, then I'll estimate the load, sketch a simple version, and go deep on the hardest part." When you make a choice, use this shape: "I'd choose A over B, because we need X, and the cost is Y." If you don't know a technology, say so and reason from what it must do.
