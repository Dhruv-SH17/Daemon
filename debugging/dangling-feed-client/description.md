## Prerequisites

- When objects start and end, and what a view does and doesn't keep alive: [Object lifetime](/learn/object-lifetime)
- What a move leaves behind: [Move semantics](/learn/move-semantics)
- Which operations invalidate iterators and references: [STL internals](/learn/stl-internals)

## Task

`FeedClient` reads a text feed from a socket. It keeps a directory of instruments, and publishes quotes and trades to handlers through a `Hub`. Two of its users are in the same file: `SpreadAlert`, which fires once, and `VolumeCounter`.

It passes a replay test that reads a whole day's file in one call. On the live feed, users report this:

> - Volume by name has rows such as `4100` and `|300`, and the real names are missing.
> - `directory().find("MSFT")` returns null, although MSFT is trading.
> - With two spread alerts on one instrument, only the first fires. Sometimes the process crashes instead.
> - A new strategy keeps its subscriptions in a `std::vector`, and gets no events at all.

Find the causes and fix them.

## Requirements

- The events and the directory must be the same however the bytes are cut up between calls to `on_bytes`.
- A handler may subscribe others, and may cancel any subscription, including its own. During an event:
  - A handler that's been cancelled isn't called any more, even for this event.
  - A handler that cancels itself can still finish, and use what it captured.
  - A new handler is first called for the next event.
  - Every other handler is called exactly once, in the order that they subscribed.
- Moving a `Subscription` passes on the responsibility for it. Assigning to one cancels what it held before.
- `Hub::size()` is the number of handlers that are subscribed.
- Keep the public functions. You may change the type of `Instrument::name`.

These limits are documented in the code, and stay: a subscription mustn't outlive its hub, handlers mustn't throw or call `on_bytes`, and a `SpreadAlert` callback mustn't destroy its alert.

## Example

```cpp
FeedClient feed;
Subscription s = feed.quotes().subscribe([](const Quote& q) { /* ... */ });
feed.on_bytes("D|7|MSFT|100\nQ|7|41000|300|41010|500\nQ|7|410");  // one quote for MSFT
feed.on_bytes("05|300|41010|500\n");                              // another one, still for MSFT
```

## Why this matters

Parsing without copying and calling back without queues are what make a feed handler fast. Both rely on everyone agreeing how long things live, and the compiler doesn't check that. Interviewers like this kind of code, because each line looks fine until you ask who owns the memory.
