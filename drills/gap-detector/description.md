## Task

Each packet on a feed carries several messages. Its header gives the sequence number of the first message, and how many there are. Work out, for each packet, which of its messages are new, and whether any were missed before it.

```cpp
struct Range { std::uint64_t first; std::uint64_t last; };  // both ends inclusive

struct Decision {
    std::uint32_t skip = 0;    // messages at the start of the packet that you already have
    std::uint32_t apply = 0;   // new messages, which follow the skipped ones
    std::optional<Range> gap;  // messages missed before this packet
};

class SequenceTracker {
public:
    explicit SequenceTracker(std::uint64_t next);
    Decision on_packet(std::uint64_t first, std::uint32_t count);
    std::uint64_t next_seq() const;  // the next message expected
};
```

## Requirements

- If `first` is after `next_seq()`, report the missing range in `gap`. Every message in the packet is new. Carry on from this packet: a gap is reported once, and someone else will request the missing messages.
- If `first` is before `next_seq()`, some or all of the messages are old. Skip exactly those.
- Afterwards, `next_seq()` is the number after the last message seen so far. It never goes down.
- A packet with a `count` of 0 is a **heartbeat**. It's sent in quiet periods, and its `first` is the number that the next message will have. It can reveal a gap too.
- Sequence numbers don't wrap, and `first + count` never overflows.

## Example

```cpp
SequenceTracker t(1);
t.on_packet(1, 3);  // apply 3. next_seq() is 4
t.on_packet(2, 4);  // skip 2, apply 2. next_seq() is 6
t.on_packet(8, 1);  // gap 6 to 7, apply 1. next_seq() is 9
t.on_packet(9, 0);  // heartbeat: nothing to do
t.on_packet(11, 0); // heartbeat: gap 9 to 10. next_seq() is 11
```
