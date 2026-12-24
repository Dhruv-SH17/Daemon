## The queue

It's the single-producer, single-consumer queue from the problem set, with fixed-size slots that hold the bytes. `head` and `tail` only ever increase, so `tail - head` is the number of packets waiting.

| Store | Load | What it makes visible |
|---|---|---|
| `tail`, release, in `publish` | acquire, in the loop | The packet's bytes |
| `head`, release, in the loop | acquire, in `publish` | That the loop has finished reading the slot |
| `stopping`, release, in `stop` | acquire, in the loop | Everything published before `stop` |

The loop hands the packet to the system **in place**, without copying it out. That's why `head` may only move after `on_packet` returns. If it moves first, the publisher can overwrite bytes that are being read.

## Stopping without losing packets

The order of two loads matters. Read `stopping` first, then `tail`:

- If `stopping` is true, the acquire load means that every earlier publish is visible, so this `tail` is final. Drain up to it and leave.
- If you read `tail` first, packets can be published, and `stop` called, between the two loads. You'd see `stopping`, leave, and lose them.

That bug would show up very rarely, so tests may well miss it. It's worth finding by reasoning.

## The histogram

Split each power of two into 16 equal buckets. The bucket comes from the position of the top bit and the 4 bits below it, so `record` is a few instructions: `std::bit_width`, a shift and an increment. Each bucket's width is at most 1/16 of its lowest value. That gives 976 buckets of 8 bytes for the whole 64-bit range, just under 8 KB.

Return the highest value of the bucket, so that the error is always on the pessimistic side, and cap it at the true maximum. HdrHistogram, a widely used library for latency, works on a similar principle.

## Measuring honestly

Time starts at `received`, which the publisher takes. If you start the clock when the loop picks the packet up, a packet that waited 100 microseconds behind a slow one looks fast. Hiding queueing like that is closely related to coordinated omission.

The clock isn't free either. `steady_clock::now` often takes about 20 to 30 ns on Linux, and it can cost much more in a virtual machine. The loop calls it twice for each packet. Production systems often read the CPU's timestamp counter directly, or use timestamps from the network card.

## Spinning

The loop never sleeps, so it notices a packet quickly but uses a whole core. Waking a sleeping thread typically costs microseconds. When cores are spare, spinning is the usual choice for the critical path. Add a pause instruction if another hyperthread shares the core.

## Follow-up questions

- **The queue is full. What should the publisher do?** For market data, dropping a packet is a gap, and stage 5 already recovers from gaps. Blocking just moves the loss into the kernel's buffer, where it's harder to see. Count it either way.
- **Where do order replies go?** To the same thread, or the system needs locks. With a second connection, use a second queue and have the loop poll both.
- **How would you lower the tail?** Pin both threads to isolated cores, touch the memory before trading starts, avoid allocation (the reference order books use node-based maps, which allocate), and then measure again.
- **Why copy the packet at all?** The network buffer gets reused. With kernel bypass, the queue can carry pointers into the card's receive ring instead, if slots are returned in time.
