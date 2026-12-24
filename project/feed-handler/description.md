## Prerequisites

**What you should already know**

- How to read binary data from a `std::span<const std::byte>`
- That packets sent by UDP can be lost, repeated or arrive out of order

**What to study first**

- In Daemon: the lessons [UDP and multicast](/learn/udp-and-multicast), [serialisation](/learn/serialisation) and [market data pipelines](/learn/market-data-pipelines)
- For practice on each half alone: the problems [ITCH parser](/problems/itch-parser) and [feed arbitration](/problems/feed-arbitration)

## Where this fits

This is the first of six stages. By the end, you'll have a small trading system:

```
packets -> feed handler -> order books -> strategy -> order manager -> exchange
```

The exchange sends every packet twice, on two separate lines, because UDP can lose packets. Your feed handler gets the packets from both lines, in whatever order they arrive. It passes on each message once, in the right order.

You're given `types.hpp`, which defines the messages, and `exchange.hpp`, a simulated exchange that the tests use. Later stages include your code as `feed_handler.hpp`.

## Task

```cpp
struct FeedStats {
    std::uint64_t delivered = 0;
    std::uint64_t duplicates = 0;
    std::uint64_t too_far = 0;
    std::uint64_t malformed = 0;
    std::uint64_t lost = 0;
};

template <class Handler>
class FeedHandler {
public:
    static constexpr std::size_t kWindow = 256;

    explicit FeedHandler(Handler& handler);

    void on_packet(std::span<const std::byte> packet);
    void give_up();

    bool waiting() const;
    std::uint64_t next_seq() const;
    const FeedStats& stats() const;
};
```

`Handler` has a function `on(const M&)` for each of the six market data messages in `types.hpp`, and a function `on_gap()`. It never calls back into the feed handler.

## The packet format

All numbers are big-endian: the most significant byte comes first. Nothing is aligned.

A packet starts with a header of 10 bytes, then has `count` messages one after another.

| Offset | Size | Field |
|---|---|---|
| 0 | 8 | Sequence number of the packet. The first packet is number 1 |
| 8 | 2 | `count`, the number of messages, which can be 0 |

Each message starts with a 2-byte length. The length doesn't include those 2 bytes. The offsets below start after them.

| Offset | Size | Field | In types |
|---|---|---|---|
| 0 | 1 | Type, an ASCII letter | All |
| 1 | 2 | Instrument | All in this table |
| 3 | 8 | Time | All in this table |
| 11 | 8 | Order id | `A`, `E`, `X`, `D` |
| 19 | 4 | Quantity, signed | `E`, `X` |
| 19 | 1 | Side, `B` for buy or `S` for sell | `A` |
| 20 | 4 | Quantity, signed | `A` |
| 24 | 8 | Price, signed | `A` |

| Type | Message | Shortest length |
|---|---|---|
| `A` | `AddOrder` | 32 |
| `E` | `Execute` | 23 |
| `X` | `Reduce` | 23 |
| `D` | `Delete` | 19 |
| `R` | `RefreshBegin` | 11 |
| `F` | `RefreshEnd` | 11 |

The exchange may add to the format later, without warning you:

- A message can be longer than its type needs. Ignore the extra bytes.
- A message can have a type that isn't in the table. Skip it. Its length is at least 1, for the type.

## Requirements

### Malformed packets

Check the whole packet before anything else. A packet is malformed if any of these is true:

- It's shorter than its header, or longer than `kMaxPacket`.
- A message, or its length, goes past the end of the packet.
- A message is shorter than its type needs, or has a length of 0.
- An `A` message has a side other than `B` or `S`.
- There are bytes left over after the last message.

Count it in `malformed`, and do nothing else with it. The handler must not see any of its messages, and its sequence number is ignored. Other values, such as a negative quantity, are passed on as they are.

### Order

`next_seq()` is the sequence number of the next packet to deliver. It starts at 1. For a packet that isn't malformed:

| Sequence number | What to do |
|---|---|
| Below `next_seq()` | Count it in `duplicates` |
| `next_seq()` | Deliver it, then any held packets that now follow on |
| Up to 255 more than `next_seq()` | Hold it until the packets before it arrive. If that number is already held, count it in `duplicates` and keep the first one |
| 256 or more above `next_seq()` | It's too far ahead to hold, so stop waiting and skip to it, as described under "Skipping ahead" |

To deliver a packet is to call `handler.on(...)` for each message in order, add 1 to `delivered`, and move `next_seq()` on by 1. A packet with no messages, or only unknown ones, is delivered like any other.

The packet's bytes belong to the caller, who reuses them as soon as `on_packet` returns.

### Giving up

`waiting()` is true while any packet is held. The caller watches the clock, and calls `give_up()` when a missing packet has taken too long.

`give_up()` does nothing if no packet is held. Otherwise, in this order:

1. Move `next_seq()` to the lowest held packet, and add the number of packets skipped to `lost`.
2. Call `handler.on_gap()` once.
3. Deliver that packet, and any held packets that follow on from it.

There may be another gap after those. Then `waiting()` is still true, and that gap needs its own call. If a packet that was given up on arrives later, it's a duplicate.

### Skipping ahead

A packet that's 256 or more above `next_seq()` means that a lot has been lost at once. Holding it isn't possible, and dropping it would be worse: if every later packet were dropped too, the feed would never recover. So, in this order:

1. Add 1 to `too_far`.
2. Give up, exactly as `give_up()` does, until no packet is held.
3. If `next_seq()` is still below the new packet, add the number of packets skipped to `lost`, move `next_seq()` to the new packet, and call `handler.on_gap()` once.
4. Deliver the new packet as usual. It counts in `delivered` as well.

This also covers a program that starts late, whose first packet has a sequence number of 1,000,000.

## Constraints

- `on_packet` and `give_up` never allocate memory. Allocate in the constructor.
- Never read outside the packet, whatever its bytes say. The tests send random bytes under AddressSanitizer.
- One thread only. Sequence numbers don't wrap around.

## Example

`packet(n)` stands for a well-formed packet with sequence number `n`.

```cpp
FeedHandler<Handler> feed(handler);
feed.on_packet(packet(1));  // delivers 1
feed.on_packet(packet(3));  // held: waiting() is true and next_seq() is 2
feed.on_packet(packet(1));  // a duplicate
feed.on_packet(packet(2));  // delivers 2, then 3

feed.on_packet(packet(6));  // held
feed.give_up();             // lost is 2, on_gap(), then delivers 6. next_seq() is 7

feed.on_packet(packet(500));  // too far ahead: lost is 495, on_gap(), then delivers 500
```

## Why this matters

Every trading firm that reads a direct feed has a component like this. Real feeds, such as Nasdaq's ITCH over MoldUDP64, use the same ideas: a sequence number, a message count, lengths before messages and two redundant lines.

Interviewers like it because it's small but unforgiving. Expect questions on how you'd recover a lost packet, why you check lengths before reading, and what happens to the book if you deliver messages out of order.
