## Approach

Keep two positions: `next_`, the first message still owed, and `known_end_`, one past the highest message known to exist. Every message between them is either held or missing. That range never exceeds `window`, so a ring of slots indexed by `seq % window` holds it all, and no two messages share a slot.

One function, `extend`, moves `known_end_` and marks what it passes as missing. Data and heartbeats both call it. That's the main simplification: `on_data` first extends to `seq + 1`, so `seq` is always a known message, and the rest of the function only asks whether it's held.

## Why losses are always at the front

A lower message is never discovered later than a higher one, so it's first due no later. Each timer call that asks for a higher message has also asked for the lower one, or did so before. So among missing messages, the lower one has at least as many requests, and if the counts are equal, it's due no later.

When a message runs out of attempts, every lower missing one already has. So the loss loop only looks at `next_`. Without that argument you'd need a third state, "lost, but not reported yet". That's also a correct solution, only longer.

## Details that catch people out

- **The last message.** A gap is normally revealed by the message after it. If the last one before a quiet period is lost, only a heartbeat reveals it.
- **Waiting after the last request.** The final NAK needs a full interval too. Declaring the loss as soon as the last request is sent makes that request pointless.
- **Not restarting the clock.** The due time belongs to each message. If new data reset a single shared timer, a busy stream would postpone the request for ever.
- **Copying the payload.** In a real receiver the buffer belongs to the network card's ring, and is reused soon after.
- **Huge jumps.** A heartbeat after a restart may be billions ahead. `extend` stops at the window, so one call can't run for minutes.

## Complexity

| Operation | Time |
|---|---|
| `on_data` | O(1), plus O(1) per message delivered or found missing |
| `on_heartbeat` | O(1) per message found missing, at most `window` |
| `on_timer`, `next_deadline` | O(window) |

Memory is `window` slots. `std::string::assign` reuses each slot's memory, so allocation stops once the slots have grown to the usual message size.

## Follow-up questions

- **How would you make `next_deadline` O(1)?** There are few distinct due times, because messages found together stay together. Keep a list of ranges, each with a due time and a count, instead of a time for each message. With many streams in one process, put one timer per stream in a [timer wheel](/problems/timer-wheel).
- **What if thousands of receivers miss the same packet?** They'd all send a NAK at once: a NAK storm. Add a random delay before the first NAK, and cancel it if another receiver's NAK, or the data itself, is seen first. The sender should also ignore repeated requests for a short time after answering one.
- **How do you choose `nak_delay`?** It should be longer than normal reordering and shorter than you can bear to be stale. With an A/B feed, it's about how far the slower line trails the faster one.
- **Should retransmissions go to the multicast group or to one receiver?** Multicast helps if many missed it. Otherwise, unicast avoids disturbing everyone else. Many exchanges use a separate channel.
- **What does the application do on `on_lost`?** For an order book, it marks the book as invalid, and rebuilds it from a snapshot.
- **What about flow control?** NAKs tell the sender about loss, not about a receiver that is slowly falling behind. Protocols such as Aeron add status messages that carry the receiver's window.
