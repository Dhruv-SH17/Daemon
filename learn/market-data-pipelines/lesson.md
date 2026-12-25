Every trading decision starts from market data: the stream of messages that says what has changed in the book. If one message is lost and you don't notice, your book is wrong, and so is every decision after it. This lesson follows a message from the exchange to a strategy, and covers what can go wrong on the way.

It assumes [UDP and multicast](/learn/udp-and-multicast), and [the design of an order book](/learn/order-book-design).

## The stages

```text
exchange -> network card -> packet handler -> decoder -> book builder -> strategy
                            order, gaps       bytes to    messages to
                            duplicates        messages    state
```

Each stage has one job. Keeping them separate lets you test each with recorded data, and replace one without touching the rest. They often run on one thread, as plain function calls, because handing data to another core costs around 100 ns or more.

## Why UDP multicast

A large exchange can have hundreds of receivers. With **multicast**, it sends each packet once, and network switches copy it to everyone who has joined the group. Everybody gets it at about the same time, and a slow receiver can't hold up the others.

The price is that UDP promises nothing. Packets can be lost, repeated or reordered. The receiver has to deal with that itself.

## Sequence numbers

Every message has a **sequence number**: 1, 2, 3 and so on. A packet often carries several messages, so its header gives the number of the first, and how many there are.

You keep one number, `next`, the message that you expect.

| The packet starts | It means | Do |
|---|---|---|
| At `next` | All is well | Apply it, and move `next` on |
| Before `next` | You have seen some or all of it | Skip that part, and apply any that's new |
| After `next` | A **gap**: something is missing | Hold it, and recover |

In quiet periods, the exchange sends **heartbeats**: empty packets that carry the next sequence number. Without them, you wouldn't notice that the last message before a pause was lost.

## Two lines, A and B

Exchanges usually send the same packets twice, on two separate networks. You listen to both, use whichever copy arrives first and drop the other. This is **arbitration**. A gap on line A is then usually filled by line B within microseconds. It also makes you slightly faster, since you take the quicker line for each packet. You'll write this in [A/B Feed Arbitration](/problems/feed-arbitration).

## Recovering from a real gap

If neither line has the message, there are two ways back:

- **Retransmission.** Ask the exchange to send messages 103 to 105 again. This suits small gaps.
- **Snapshot.** Get the whole book as it stood after some message number, and carry on from there. This suits large gaps, and starting in the middle of the day.

Snapshots have a subtle problem: the market keeps moving while the snapshot is on its way. The recipe is:

1. Start **buffering** the live updates.
2. Get a snapshot. It says "this includes everything up to message N".
3. Throw away buffered updates numbered N or below.
4. Check that the first one left is N + 1. If it's later, the snapshot is too old, so wait for a newer one.
5. Apply the rest in order. You're live again.

The order of steps 1 and 2 matters. If you fetch the snapshot first, an update that arrives between the two is lost.

While you recover, the book is **not usable**. Tell the strategy so, and it should cancel its quotes. Trading on a stale book is worse than not trading.

## Decoding

Exchange formats are usually binary, with fixed fields at fixed positions, so that decoding is a few loads and byte swaps. [Serialisation](/learn/serialisation) covers how. Check every length before you read, even though you trust the sender.

## When the consumer is too slow

A burst can arrive faster than a consumer handles it. You can:

- **Queue** everything. Nothing is lost, but the consumer falls further and further behind, and acts on old prices.
- **Conflate**: keep only the latest state for each instrument. The consumer skips the intermediate values, and is always up to date.
- **Drop** and recover, for a component that can rebuild from a snapshot.

Conflate **state**, such as a quote. Never conflate **events**, such as trades or your own fills, because each one counts.

The time that a message waits in a queue is usually invisible, unless you measure from the moment it reached the network card. Use the card's hardware timestamps for that.

## Checking that you're right

Some venues send a **checksum** of the top of the book, so that you can compare yours. Without one, you can still check for signs of trouble: a book that stays crossed, a cancel for an unknown id, a negative quantity, or an execution against an order that isn't in the book. Any of them means recover, and tell a person if it keeps happening. A trade at a price that you can't see isn't proof of a fault, because many exchanges allow hidden orders.

## Common mistakes

- **Applying an update that the snapshot already includes.** It does no harm if the message sets a quantity. It corrupts the book if it adds to one.
- **Treating sequence numbers as per packet** when they are per message.
- **Declaring a gap at once**, when the other line would have filled it a few microseconds later.
- **Leaving the old book visible during recovery.**
- **Logging or allocating on the hot path**, which makes you slow in a burst, just when it matters.

## In an interview

"How would you build a feed handler?" Draw the stages, then talk mostly about loss, because that's where the difficulty is. Say how you detect a gap, how long you wait for the other line, how you recover, and what the strategy sees in the meantime.

A good sentence: "I buffer first and request the snapshot second, then I only go live if the buffer continues from exactly the snapshot's sequence number."
