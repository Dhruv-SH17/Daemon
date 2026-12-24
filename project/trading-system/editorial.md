## Approach

The feed handler calls a handler object. Make that object own the books, and have it record which instruments are due instead of acting on them. Each public function then has two steps: apply what happened, and quote what's due.

```
apply:  feed handler -> Market (books, list of due instruments)
act:    for each due instrument -> strategy -> order manager
```

The list is a vector of instruments with a flag for each, so an instrument that changes five times in a packet is quoted once. Clearing it touches only what changed.

## Why not quote inside the handler?

A trade that takes out a price level and a new order behind it can arrive as three messages in one packet. Quoting after each means sending orders based on books that existed for no one. It also costs messages, and exchanges limit those.

The other extreme, quoting everything after every packet, is slow. It also resends rejected orders for ever, because the order manager can't tell a repeated target from a new decision.

## The gap clock

Remember which sequence number you're waiting for, and since when. The time restarts only when that number changes. Two mistakes are common:

- **Restarting on every packet.** Packets arrive every few microseconds, so the timeout never expires while the market is busy, which is when it matters.
- **Checking the clock before the packet.** That throws away a repair that has just arrived.

A long outage needs no code here. The feed handler jumps ahead and calls `on_gap` from inside `on_packet`, which makes every instrument due like any other gap.

A real system asks for the missing packet again, or takes a snapshot. Here the exchange refreshes each book regularly, so waiting is enough.

## Ownership

`FeedHandler` holds a reference to its handler. If the system were moved, that reference would still point to the old object, so copying and moving are deleted. The member order matters too: declare the handler before the feed handler that refers to it.

## Two positions

The order manager and the strategy both keep a position. That's deliberate. The order manager's is for safety, and the strategy's is for decisions. Comparing them is a cheap check on both.

## Complexity

A packet costs the work for its messages, plus one quote for each instrument that changed.

## Follow-up questions

- **How would you test this at scale?** Time is an argument and the gateway is a template parameter, so a recorded day can be replayed with the same result every time.
- **Should a gap withdraw all quotes?** Here a packet can hold any instrument, so you can't know what was lost. If each instrument had its own sequence numbers, only one would be affected.
- **How would you react faster?** Withdraw quotes as soon as a gap appears, not after the timeout. That costs queue position each time packets merely arrive out of order. You could also split instruments across cores.
- **What if there's silence, with no packets at all?** Nothing here notices, so the old quotes stay live until data returns. Exchanges send regular heartbeats for this reason, and a system should withdraw its quotes when they stop.
- **What if the system restarts in the middle of the day?** Positions and live orders must be recovered from the exchange or a log before quoting.
