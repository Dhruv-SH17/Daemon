## Approach

Keep `next_`, the sequence number owed to the consumer, and a ring of `window` slots indexed by `seq % window`. A buffered packet always lies above `next_` and less than `window` ahead of it. That range holds fewer than `window` numbers, so two buffered packets never compete for a slot.

A `std::map<seq, Packet>` gives the same results and is a fair first answer. The ring avoids an allocation and a tree walk for each buffered packet, and it limits memory when a line sends rubbish.

## Details that catch people out

- **Overflow.** `seq >= next_ + window` goes wrong when the addition wraps near the top of the range. Once `seq >= next_` is known, `seq - next_ >= window` is always safe.
- **Clearing slots.** If delivery doesn't mark the slot empty, the packet one window later looks like a duplicate and is dropped.
- **Declaring a loss across several gaps.** With 5 and 8 buffered and `next_` at 3, `declare_lost_before(8)` must deliver 5 and count 3, 4, 6 and 7 as lost. Then it must carry on and deliver 8.
- **Huge jumps.** Joining late or changing session can move the stream forward by billions. Once nothing is buffered, the rest is a subtraction.

## Why "confirmed" needs both lines

If A sends 1 then 3, packet 2 may be lost on A but still on its way on B. Asking for a retransmission straight away wastes bandwidth and may be slower than waiting for B. Once both lines have passed the gap, waiting only helps if a packet was reordered. Real systems usually also start a short timer when the gap opens, because one line can go quiet.

## Complexity

| Operation | Time |
|---|---|
| `on_packet` | O(1), plus O(1) per packet delivered |
| `declare_lost_before` | O(window) |
| `gap` | O(window) |

Each packet is buffered and delivered at most once, so the total cost of delivery is linear in the number of packets.

## Follow-up questions

- **What does the caller do with `too_far`?** The packet isn't kept, so `gap()` may be empty even though the stream has jumped ahead. The caller should treat it as a large loss: rebuild from a snapshot, then call `declare_lost_before` with the first sequence number the snapshot doesn't cover.
- **How would you make `gap()` O(1)?** Track the lowest buffered sequence number. It changes when a packet arrives inside the gap, and must be found again after each run is delivered. A bitmap of full slots lets you search 64 slots at a time.
- **What if a packet holds several messages?** Protocols often send a first sequence number and a count. A packet can then be partly new, so skip the messages below `next_` and deliver the rest.
- **How would you use two threads, one per line?** It's usually simpler to poll both sockets from one thread. With two, both would compete for `next_`, and delivery still has to be serialised.
