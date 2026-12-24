Once the software is fast, what's left is hardware: how switches forward, how far the signal travels, and whether logic can move into the network card itself. And you can't improve what you can't measure, so you also need clocks that agree to well under a microsecond. This lesson builds on [The TCP/IP stack](/learn/tcp-ip-stack).

## How a switch forwards

A switch reads the destination address of a frame, and sends it out of the right port. It can do that at two moments:

- **Store-and-forward:** receive the whole frame, check it, then send it. Each switch adds one full serialisation delay: 1.2 µs for a full frame at 10 Gbit/s.
- **Cut-through:** start sending as soon as the address has been read. The delay is about the same for every frame size.

```
store-and-forward   in  [==========]
                    out             [==========]
cut-through         in  [==========]
                    out   [==========]
```

Cut-through has limits. The check is at the *end* of the frame, so a damaged frame has already been passed on when the error is found. It only works if the output port is free. And if the output link is faster than the input, the switch must store the frame first, or it would run out of bytes part-way through.

Approximate delays through one device:

| Device | Delay |
|---|---|
| Layer 1 switch, which copies the signal without reading it | About 5 ns |
| FPGA-based switch or multiplexer | Tens of ns, up to about 100 |
| Low-latency cut-through switch | A few hundred ns |
| General data centre switch or router | About 1 µs or more |

A **layer 1 switch** works like a remote-controlled patch panel. It can copy one input to many outputs, which is ideal for market data. It can't merge several inputs into one, since that needs a buffer and a decision.

## Microbursts

Suppose ten servers each send one full frame to the same port at the same instant. The port can only send one at a time, so the last frame waits for nine others: about 11 µs at 10 Gbit/s. If the buffer is full, frames are dropped. This is a **microburst**. A graph of traffic per second shows a link that's nearly idle.

Bursts happen exactly when prices move, so they hit when you care most. Compare delay per packet, not average load.

## Distance

Light in fibre covers about 200,000 km per second, so **5 ns per metre**, or 5 µs per kilometre, each way. Two consequences:

- **Co-location.** Firms rent space in the exchange's own data centre. Exchanges often make every customer's cable the same length, so nobody gains from a better place in the room.
- **Microwave.** Radio in air travels at nearly the full speed of light, about 3.3 ns per metre, and in a straighter line than cables. It carries much less data, and rain disturbs it. So firms send only the most important data over it, and keep fibre as a backup.

## FPGAs

A **field-programmable gate array** is a chip whose circuits you define. The logic isn't a program that a processor runs. It's a pipeline that handles the bytes as they arrive from the wire.

- **Speed.** It can react in tens to a few hundred nanoseconds from wire to wire. A very good software system with kernel bypass needs around 1 to 2 µs.
- **Consistency.** There's no cache, scheduler or interrupt, so the worst case is close to the average.
- **Cost.** Development is slow and specialised, with builds that take hours. Complex logic and frequent changes are hard.

A common design splits the work. The FPGA decodes the feed, filters it, makes simple decisions and checks risk limits. Software sets its parameters and does the thinking.

## Why clocks matter

Suppose one machine stamps a packet at 10:00:00.000100, and a second stamps it at 10:00:00.000090. Did it arrive before it was sent? No, the clocks disagree. An ordinary quartz clock drifts by some tens of parts per million. **1 ppm is 1 µs every second**, so without correction, errors reach milliseconds within minutes.

There are legal reasons too. EU rules (MiFID II, RTS 25) require firms doing high-frequency trading to keep their clocks within 100 µs of UTC, with timestamps to 1 µs or finer.

## NTP and PTP

Both work by exchanging timestamps with a better clock:

```
master  t1 ----- Sync ------>  t2  slave
master  t4 <-- Delay_Req ----  t3  slave

offset = ((t2 - t1) - (t4 - t3)) / 2
delay  = ((t2 - t1) + (t4 - t3)) / 2
```

The formula assumes that both directions take the same time. If they differ by X, the result is wrong by X / 2, and repeating the measurement doesn't reveal it.

| | NTP | PTP (IEEE 1588) |
|---|---|---|
| Usual timestamps | In software | In the network card and the switches |
| Typical accuracy on a local network | Tens of µs to 1 ms | Well under 1 µs, often tens of ns |
| Special hardware | No | Yes, for good results |

The main difference isn't the formula. It's **where the timestamp is taken**. In software, the time includes interrupts and scheduling, which vary by microseconds. With **hardware timestamping**, the card records the moment when the packet passes its connector. NTP improves a lot with hardware timestamps, and PTP without them is much worse.

PTP-aware switches help too. A **boundary clock** synchronises itself, then acts as master for the next machines. A **transparent clock** measures how long each PTP message waited inside it, and writes that in the message, so that queueing can be subtracted. The master at the top, the **grandmaster**, usually takes its time from GPS or another satellite system.

On Linux, `ptp4l` synchronises the card's clock with the network. `phc2sys` then synchronises the system clock with the card's.

## Measuring latency honestly

A program that stamps packets when `recv` returns doesn't see the time they spent waiting before that. The best measurement is outside the server: passive **taps** copy the traffic on the way in and on the way out to a capture card, which stamps both with *one* clock. Then the difference is the true **tick-to-trade** time, and no synchronisation is needed.

## Common mistakes

- **Comparing one-way times from two unsynchronised machines.** Use round trips, or one clock.
- **Counting serialisation once per switch for cut-through.** It's once in total.
- **Quoting a switch's delay and forgetting its queue.** Under load, queueing dominates.
- **Letting the clock jump.** Use a monotonic clock for intervals. The wall clock can be stepped.

## In an interview

Expect "cut-through or store-and-forward?", "why PTP rather than NTP?", and "how would you measure your system's latency?" For the last one: "I'd tap the wire on both sides and stamp with one hardware clock. Software timestamps hide the queueing before my code runs, and that's worst in bursts."
