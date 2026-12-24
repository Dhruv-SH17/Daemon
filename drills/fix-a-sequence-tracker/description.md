## Task

A feed sends UDP packets that each carry several messages. The header has the sequence number of the first message, and a count. The code you're given works out which messages in a packet are new, but it has bugs. Find and fix them.

```cpp
struct Result {
    std::uint64_t missing = 0;  // messages lost just before this packet
    std::uint16_t skip = 0;     // messages at the start that were already seen
    std::uint16_t take = 0;     // new messages, after the skipped ones
};

class SequenceTracker {
public:
    explicit SequenceTracker(std::uint64_t first);
    Result on_packet(std::uint64_t first, std::uint16_t count);
    std::uint64_t next() const;  // the next sequence number expected
};
```

## Requirements

- Every message at or after `next()` is new. Every one before it has been seen, or reported missing.
- A packet that is entirely old gives `missing = 0`, `take = 0` and `skip = count`, and changes nothing.
- A packet can be partly old: after a retransmission, the server may group messages differently. Skip the old part and take the rest.
- If a packet starts after `next()`, report the gap in `missing` once, take the whole packet, and carry on after it. This class doesn't recover lost messages.
- A packet with `count = 0` is a heartbeat, sent when the feed is quiet. Its `first` is the number the next message will have, so it can reveal a gap too.

## Example

With `next() == 10`:

| Packet | `missing` | `skip` | `take` | `next()` after |
|---|---|---|---|---|
| first 10, count 3 | 0 | 0 | 3 | 13 |
| first 11, count 4 | 0 | 2 | 2 | 15 |
| first 20, count 1 | 5 | 0 | 1 | 21 |
| first 23, count 0 | 2 | 0 | 0 | 23 |
