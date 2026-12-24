Trading design questions reuse a few ideas: sequence numbers, one writer for each piece of state, bounded queues, and recovery by replay. This lesson applies the steps from [A method for system design](/learn/system-design-method) to three systems. Sketch your own answer to each before you read on. Times are rough.

## Design 1: market data distribution

**The question.** Take an exchange's feed and deliver book updates to 50 strategies.

**Clarify.** 5,000 symbols and a peak of 2 million messages a second. Some strategies need every update within microseconds. Dashboards only need the latest price.

**Estimate.** 500 ns for each message on one thread. At 50 bytes each, it's 0.8 Gbit/s by multicast, but 40 Gbit/s if sent to 50 clients one by one. So the fast path uses multicast.

```
line A --> arbiter --> books, sharded --> publisher --> multicast, numbered
line B -->    |        by symbol                   \--> snapshots
              v                                     \--> TCP, conflated
        gap recovery
```

**One message.** The arbiter takes whichever copy arrives first, by sequence number, and drops the other. One thread updates the book for that symbol. The publisher adds its own sequence number and sends one packet.

**The hard parts.**

- **Scaling.** Each shard has one writer, so there are no locks. Order holds for each symbol, but not between shards. Say so.
- **Gaps.** If both lines miss a message, mark the book as stale, buffer what follows, and request a replay or snapshot. Never publish a wrong book as if it were right.
- **Late joiners.** Buffer live updates, load a snapshot that's correct up to number N, drop buffered updates up to N, and apply the rest.
- **Slow consumers.** Give each TCP client a **conflating queue**, which keeps only the latest quote for each symbol. Its memory is bounded.

**Failure.** Run two independent instances, both publishing. Strategies take whichever copy comes first.

## Design 2: an order gateway with risk checks

**The question.** Check orders from 20 strategies against limits, and send them to the exchange.

**Clarify.** A few thousand orders a second, with under 5 µs added. Limits apply to each strategy and to the firm. After a crash, we must know every open order.

```
strategies --> rings --> gateway thread --> session --> exchange
                         check, reserve <-- acks, fills
                              |
                              v
                      journal and standby
```

**One order.** Read it from the strategy's ring. Check its fields, size, notional value, price, position limit and message rate. Reserve the quantity, record the order, then send it.

**The hard parts.**

- **Check and reserve in one step.** If two threads check the firm's limit together, both can pass. One thread that owns all the risk state avoids that.
- **Count open orders.** Use the worst case: every open order on that side fills. When you cancel an order, release its reservation only when the exchange **confirms** it.
- **Uncertainty.** If the connection drops after a send, assume that the order may be live. Sequence numbers show what was missed when you reconnect.
- **Durability against speed.** An `fsync` for each order breaks the budget. Send the record to a second machine's memory, and write to disk in the background. Say what's lost if both machines fail together.
- **Kill switch.** Keep it on a separate path. It blocks new orders and cancels open ones.

**Failure.** The standby rebuilds the open orders from the journal, and compares them with the exchange **before** it sends anything new.

## Design 3: a matching engine

**The question.** Design the core of an exchange.

**Clarify.** 1,000 symbols, 500,000 messages a second at the peak, price-time priority. No confirmed order is ever lost.

```
gateways --> sequencer --> numbered stream --> engine (primary) --> events
                                          \--> engine (replica)
                                          \--> journal
```

**One order.** The **sequencer** gives it a number, and that number defines fairness. The engine matches it against the book and emits events: private ones to the members involved, and public ones to the market data feed.

**The hard parts.**

- **One thread per book.** Matching happens in sequence, so locks would only slow it down. To scale, put different symbols on different engines.
- **The book.** Price levels in an array, a linked list of orders in each level, and a map from order id to its node, so that cancels are O(1). Take memory from pools.
- **Determinism.** The same input must give the same state on every replica. Time comes from the sequencer, not the local clock.
- **When is an order accepted?** Only once it's safe, in a replica's memory or on disk. Then send the acknowledgement.

**Failure.** The replica has the same book and takes over at the next message number. A majority vote or a controlled switch makes sure that only one engine publishes.

## What they have in common

1. **One writer** for each piece of state. Shard to scale.
2. **Number everything.** Gaps, repeats and replay become simple.
3. **Bound every queue**, and decide what to drop.
4. **Snapshot plus updates** for anyone who joins late.
5. **When unsure, stop.** Don't trade on a stale book or an unknown order.

## Common mistakes

- **A lock around the whole book**, with threads added "for speed".
- **Forgetting the way back.** Acknowledgements, fills and rejects are half of a gateway.
- **Only drawing the good day.** Gaps, reconnects and restarts are where the marks are.

## In an interview

Trace one message and give each step a time. Then offer to go deeper: "The interesting part is what happens when we lose the connection with orders in flight. Shall I go through that?"
