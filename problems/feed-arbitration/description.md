## Prerequisites

**What you should already know**

- That UDP packets can be lost, duplicated or arrive out of order
- What a sequence number is for
- Arrays used as circular buffers

**What to study first**

- [Multicast](https://en.wikipedia.org/wiki/Multicast), and why exchanges use it for market data
- Line arbitration: exchanges send the same data on two feeds, A and B, so that a packet lost on one can be taken from the other
- Gap handling: buffer what comes after a missing packet, and decide when to give up on it
- In Daemon: problem 7, Ring Buffer with Raw Storage

## Task

Exchanges often send market data by UDP multicast, which can lose or reorder packets. To make up for this, they send the same packets on two lines, A and B. Write the arbiter that merges both lines into one stream: in order, with each packet delivered at most once.

```cpp
enum class Line { a, b };
struct Packet { std::uint64_t seq; std::uint64_t data; };
enum class Outcome { delivered, buffered, duplicate, too_far };
struct Gap { std::uint64_t first; std::uint64_t last; bool confirmed; };  // both ends inclusive

class FeedArbiter {
public:
    FeedArbiter(std::uint64_t first_seq, std::size_t window);

    template <class Deliver>
    Outcome on_packet(Line line, const Packet& packet, Deliver&& deliver);

    template <class Deliver>
    std::uint64_t declare_lost_before(std::uint64_t seq, Deliver&& deliver);

    std::optional<Gap> gap() const;
    std::uint64_t next_seq() const;
    std::size_t buffered() const;
};
```

`next_seq()` is the sequence number the arbiter must deliver next. It starts at `first_seq`. `buffered()` is the number of packets held back.

## Requirements

**`on_packet`** applies the first rule that matches:

1. `seq < next_seq()`: return `duplicate`. The packet was already delivered or declared lost.
2. `seq` is `window` or more ahead of `next_seq()`: drop it and return `too_far`.
3. A packet with this `seq` is already buffered: return `duplicate`.
4. `seq > next_seq()`: buffer a copy and return `buffered`.
5. `seq == next_seq()`: call `deliver(packet)`, then deliver any buffered packets that directly follow it, in order. Return `delivered`.

**`declare_lost_before(seq, deliver)`** gives up on every packet below `seq` that hasn't arrived.

- Buffered packets below `seq` are not lost. Deliver them, in order.
- `next_seq()` becomes `seq`, then moves on past any buffered packets that directly follow, which are delivered too.
- It returns how many sequence numbers were lost.
- If `seq <= next_seq()`, it does nothing and returns 0.

**`gap()`** describes the first missing range. If nothing is buffered, it returns `std::nullopt`. Otherwise `first` is `next_seq()`, and `last` is the number just before the lowest buffered packet.

`confirmed` is `true` once **both** lines have sent a packet with a sequence number above `last`. Until then, the slower line may still fill the gap. Every packet passed to `on_packet` counts here, whatever its outcome.

## Constraints

- `window` is at least 1. It need not be a power of two.
- Sequence numbers never wrap round, but they can be close to the largest `uint64_t`.
- No memory is allocated after construction.
- `on_packet` takes O(1) time, plus O(1) for each packet delivered. The other functions take at most O(`window`), however large the jump in `declare_lost_before`.
- `deliver` takes a `const Packet&`, doesn't throw, and doesn't call the arbiter.
- Two packets with the same `seq` always have the same `data`.
- All calls come from one thread.

## Example

```cpp
FeedArbiter arb(1, 8);
arb.on_packet(Line::a, {1, 10}, deliver);  // delivered: 1
arb.on_packet(Line::a, {3, 30}, deliver);  // buffered
arb.gap();                                 // {2, 2, false}: B may still have it
arb.on_packet(Line::b, {1, 10}, deliver);  // duplicate
arb.on_packet(Line::b, {2, 20}, deliver);  // delivered: 2, then 3

arb.on_packet(Line::a, {6, 60}, deliver);  // buffered
arb.on_packet(Line::b, {6, 60}, deliver);  // duplicate
arb.gap();                                 // {4, 5, true}: neither line sent them in time
arb.declare_lost_before(6, deliver);       // delivers 6, returns 2
arb.next_seq();                            // 7
```

## Why this matters

Taking whichever copy arrives first lowers latency as well as loss, so an arbiter sits near the front of many market data systems. A gap matters because an order book built from the feed can't be trusted from that point. When one is confirmed, the handler usually asks for a retransmission or rebuilds from a snapshot.
