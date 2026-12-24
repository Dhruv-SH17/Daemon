There were two bugs:

- `first < next_` threw away the whole packet, including new messages at its end. Those messages are then never delivered, and never reported as missing either, until the next packet shows a gap.
- Heartbeats were ignored. If the last packet before a quiet spell is lost, only a heartbeat can reveal it. Without that check the book stays wrong until the next trade, which could be minutes.

Think of a packet as a half-open range `[first, end)` and compare it with `next_`. There are only three cases: all old, partly old, and nothing old.

This matches how real protocols work. MoldUDP64, for example, puts a session, a 64-bit sequence number and a 16-bit message count at the front of each packet, and uses a count of zero as a heartbeat.
