## Prerequisites

**What you should already know**

- That UDP can lose, repeat and reorder packets
- Arrays used as circular buffers
- How to drive a class with a clock that's passed in, rather than one it reads itself

**What to study first**

- The lesson [UDP and multicast](/learn/udp-and-multicast), and its drill on building retransmission requests
- Negative acknowledgements (NAKs): the receiver stays silent while all is well, and speaks up only when something is missing
- In Daemon: problem 21, A/B Feed Arbitration. This problem adds time and retransmission to the same idea

## Task

Write the receiving half of a reliable protocol on top of UDP. It delivers messages in order, asks the sender for the ones that are missing, asks again if there's no answer, and finally gives up. It doesn't touch sockets or read a clock. The caller passes in the time, and a handler carries out the actions.

```cpp
struct Config {
    std::uint64_t first_seq = 1;
    std::size_t window = 1024;          // at least 1
    std::uint64_t nak_delay = 0;        // from noticing a loss to the first NAK
    std::uint64_t retry_interval = 1;   // from one NAK to the next, at least 1
    int max_naks = 3;                   // 0 or more
    std::uint64_t max_nak_count = 64;   // most messages in one NAK, at least 1
};

class NakReceiver {
public:
    explicit NakReceiver(const Config& config);

    template <class Handler>
    void on_data(std::uint64_t now, std::uint64_t seq, std::string_view payload, Handler& handler);

    void on_heartbeat(std::uint64_t now, std::uint64_t next_unsent);

    template <class Handler>
    void on_timer(std::uint64_t now, Handler& handler);

    std::uint64_t next_seq() const;
    std::optional<std::uint64_t> next_deadline() const;
};
```

The handler has three functions:

```cpp
void on_message(std::uint64_t seq, std::string_view payload);
void on_nak(std::uint64_t first, std::uint64_t count);    // send a request for these
void on_lost(std::uint64_t first, std::uint64_t count);   // these will never be delivered
```

## Which messages are missing

`next_seq()` is the first message that has been neither delivered nor declared lost. It starts at `first_seq`.

The receiver also tracks the messages it knows about: those from `next_seq()` up to a **known end**, which starts at `first_seq`. Each is either held, because it arrived early, or missing. A message becomes missing when the known end moves past it. It's then **due** at that time plus `nak_delay`.

The known end never goes back, and never goes past `next_seq() + window` as it was when the call began. Anything beyond that limit is simply forgotten. Later data or heartbeats will reveal it again.

## Requirements

**`on_data`** applies the first rule that matches:

1. `seq < next_seq()`: ignore it.
2. `seq` is `window` or more ahead of `next_seq()`: drop the payload, and move the known end to the limit. `seq` itself isn't stored.
3. The message is already held: ignore it.
4. Otherwise, accept it. Messages between the old known end and `seq` become missing. Then deliver everything that's now in order, with `on_message`.

**`on_heartbeat`** says that every message before `next_unsent` has been sent. Move the known end up to it, within the limit. A `next_unsent` that isn't past the known end changes nothing.

**`on_timer`** handles every missing message whose due time is at or before `now`, in two steps:

1. **Losses.** A due message that has already been asked for `max_naks` times is lost. Pass over it, and deliver whatever is then in order.
2. **NAKs.** Every other due message is asked for once now, and is next due at `now + retry_interval`. Join neighbouring messages that are asked for in this call into as few requests as possible, in ascending order. When a run is longer than `max_nak_count`, fill each request before starting the next.

**Always**

- Every message is reported exactly once, through `on_message` or `on_lost`, in ascending order across both. One `on_lost` call covers each run of consecutive lost messages that isn't interrupted by a delivery.
- `next_deadline()` is the earliest due time of any missing message, or `nullopt` if none is missing. The caller uses it to set a timer.
- `payload` is only valid during the call, so copy it if you keep it.

## Constraints

- `now` never goes back. Sequence numbers and times stay below 2^62, but may jump by any amount.
- Memory is limited to `window` messages. Each call takes O(window) time at most. `on_data` takes O(1), plus the number of messages that it delivers or finds missing.
- The handler doesn't throw, and doesn't call the receiver. Everything runs on one thread.

## Example

With `first_seq = 1`, `nak_delay = 10`, `retry_interval = 100`, `max_naks = 2` and a large window:

| Time | Call | Handler calls |
|---|---|---|
| 0 | `on_data(1, "a")` | `on_message(1, "a")` |
| 5 | `on_data(4, "d")` | none: 2 and 3 are missing, due at 15 |
| 15 | `on_timer` | `on_nak(2, 2)` |
| 40 | `on_data(2, "b")` | `on_message(2, "b")` |
| 115 | `on_timer` | `on_nak(3, 1)` |
| 215 | `on_timer` | `on_lost(3, 1)`, then `on_message(4, "d")` |

## Why this matters

Exchanges and trading firms move most of their data by multicast, where TCP can't be used. Reliability is then the application's job. The same design is found in messaging systems that trading firms use, and in the retransmission services that exchanges offer. Getting the timing wrong is costly either way: ask too soon and you flood the sender because of simple reordering, too late and the book is stale.
