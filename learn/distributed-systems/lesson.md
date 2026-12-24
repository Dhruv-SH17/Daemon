A system is distributed when it runs on several machines that talk over a network. You do it to survive a failed machine, or because one machine isn't enough. The price is a new kind of problem: when a reply doesn't come, you **can't tell** whether the other side is dead, slow, or did the work and lost the answer.

Every idea in this lesson is a way of living with that.

## Time and order

Two machines' clocks never agree exactly. With ordinary NTP they typically differ by under a millisecond on a local network and by milliseconds or tens of them over the internet, while careful PTP set-ups get well below a microsecond. So "which came first?" can't always be settled by comparing timestamps from two machines.

What you can know is cause and effect. Event A **happened before** B if they were on the same machine in that order, or if A sent a message that B received, or through a chain of those. If neither happened before the other, they're **concurrent**.

- A **Lamport clock** is one counter. Add 1 for each event. On receiving a message, take `max(mine, theirs) + 1`. If A happened before B, A's number is smaller. The reverse isn't true: a smaller number doesn't prove anything.
- A **vector clock** keeps one counter for each machine. By comparing two of them you can tell exactly whether the events were ordered or concurrent.

## Replication

Keep copies on several machines, and one can fail. The question is when to tell the client "done".

| | Reply after | If the leader dies |
|---|---|---|
| Asynchronous | The leader has it | Recent writes can be lost |
| Synchronous | Every replica has it | Nothing lost, but one slow replica stops everything |
| Quorum | A majority has it | Nothing lost, and a minority can be slow or dead |

With `N` copies, write to `W` and read from `R`. If `W + R > N`, every read overlaps the latest completed write in at least one place. With five copies, `W = 3` and `R = 3` works, and any two machines can fail.

## Consensus and Raft

**Consensus** means that a group agrees on one sequence of values, even though some members fail. Raft is the version most people learn. A group of five works like this:

1. **One leader at a time.** Time is divided into numbered **terms**. A server that hears nothing from a leader for a random timeout starts a new term and asks for votes. A majority makes it the leader. Each server votes once in a term, so a term can't have two leaders.
2. **The leader orders everything.** Clients send it commands. It adds them to its log and sends them to the followers.
3. **An entry is committed when a majority stores it.** Then it can be applied and the client told.
4. **Followers check that logs match.** Each message names the entry just before the new ones. If a follower doesn't have it, it refuses, and the leader goes back further.

Why does this keep data safe? **Any two majorities share a member.** A new leader needs votes from a majority, and a server refuses to vote for anyone whose log is less up to date than its own. So the winner must have every committed entry.

One subtlety is often asked. A leader may only count copies for entries from **its own term**. An older entry can be on a majority and still be replaced later.

If the network splits a group of five into three and two, the three carry on and the two can't commit anything. An old leader among the two may still take commands, but it can never confirm them. That's the choice the **CAP theorem** describes: during a partition, a system either refuses some requests or gives answers that may be out of date. It says nothing about normal running, when the everyday trade is between consistency and latency.

## Exactly once

A client sends "buy 100" and the connection drops. If it sends again, it might buy 200. If it doesn't, it might buy none.

- **At most once:** never retry. Messages can be lost.
- **At least once:** retry until acknowledged. Messages can be repeated.

**Exactly-once delivery** over an unreliable network isn't possible. What you can have is exactly-once **effect**: deliver at least once, and make repeats harmless. Give each request an id, remember the ids you've handled, and return the first answer again. An operation that's safe to repeat is called **idempotent**. Setting a value to 5 is idempotent, and adding 5 isn't.

When a product advertises "exactly once", it means this, and usually only inside its own boundary.

## Spreading data

When one machine can't hold everything, split it into **shards** by key. `hash(key) % n` spreads the keys well, but changing `n` moves nearly all of them. **Consistent hashing** puts machines on a ring of hash values so that a new machine takes over only its own share, about `1/n` of the keys when there are now `n` machines. A key belongs to the first machine at or after it on the ring, wrapping round at the end. One point for each machine gives very uneven shares, so each gets a few hundred points, called **virtual nodes**.

## How exchanges do it

A matching engine must be fair, fast and never lose an order. Most designs use **state-machine replication**, organised around a sequencer:

```
gateways --> sequencer --> numbered stream --> engine A (primary)
                                          \-> engine B (replica)
                                          \-> log, market data, risk
```

The **sequencer** gives every input a number. Every engine reads the same stream, in the same order. If the engine is **deterministic**, all copies have identical state at message 1,000,000, and a replica can take over at once. Recovery is a replay of the log.

This gives one total order without a vote for each message on every component. The sequencer itself is now the critical part, so it's replicated, often with a Raft-like protocol, or with a standby that must have each message before it's released.

Determinism takes discipline: no reading the local clock, no random numbers, no dependence on thread timing. When logic needs the time, the sequencer stamps it into the message.

## Common mistakes

- **Treating a timeout as a failure.** It means "I don't know". Retry with the same id, or ask.
- **Two leaders after a partition**, called split brain. Require a majority, and have receivers reject messages with an old term.
- **An even number of nodes.** Four nodes need a majority of three, so they survive one failure, the same as three nodes.
- **Using wall-clock timestamps to decide the latest write.** A machine with a fast clock always wins.

## In an interview

Start with the failure: "what if this machine dies just after replying?". Then say which guarantee you need, and pick the cheapest design that gives it. A good sentence is: "I'd deliver at least once and make the handler idempotent, because exactly-once delivery isn't possible across a network." For anything about exchanges, bring up the sequencer and deterministic replay.
