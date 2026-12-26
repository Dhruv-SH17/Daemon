The last answer was built for a finished log. Adding a message and running it again costs 8 million steps for 200 machines, a few milliseconds each time. Making those loops faster won't save it. The question is why one message should cost so much.

**What can one message change?** The table holds the best route between every two machines, without the new message. Now add one edge, from the sender `s` to the receiver `r`, with cost `w`. For a pair (a, b), either the best route doesn't use the new edge, and the old number is still right, or it does. If it does, it uses it **once**: going through twice means going round a loop, and with no negative loops that never helps. So the route is:

```
a ... s   then   s to r   then   r ... b
```

The two outer parts don't use the new edge, so their best costs are already in the table. The new value is:

```
min(old[a][b], old[a][s] + w + old[r][b])
```

That's one step for each pair: O(n^2), or 40 thousand steps in place of 8 million. If `w` isn't below `old[s][r]`, nothing changes at all, and `add` is O(1). On a quiet network most messages end there, because only an unusually quick one tells you anything.

**Refusing a message.** The log was fine before, so any new negative loop goes through the new edge. The best way to complete that loop is the shortest path from `r` back to `s`, which is in the table. If `old[r][s] + w < 0`, refuse. It takes O(1), and happens **before** anything changes. Updating first and checking later leaves you with a spoilt table and no way back, unless you copy it every time.

**Is updating in place safe?** The loop reads row `r` and column `s` while it writes. Could it read a number that it has already changed? A new value for `old[a][s]` would be `old[a][s] + w + old[r][s]`. The check has just shown that `w + old[r][s]` isn't negative, so it's never smaller. The same goes for row `r`. An interviewer may well ask this.

**Say what `false` means.** It means "doesn't fit with what I've accepted", not "this message is the corrupt one". If a corrupt message arrives first, the honest ones are refused after it. Raise this before you're asked. A real system would count refusals for each machine and warn somebody.

**Another way.** Keep only the direct limits, and one set of clock values that satisfies them. Those values can be used to make every cost zero or more, so a question about one pair is two runs of Dijkstra. That's O(n^2) per question without a heap. It's a fair choice if there are far more messages than questions, or if the graph is sparse.

**Follow-up: messages expire after an hour, since clocks do drift.** Removing a limit is the hard direction: the table doesn't say which routes relied on it. One answer is to rebuild at intervals. A neater one is to keep tables for blocks of time, and combine the few that cover the last hour. Another is the approach above, where removing a limit never breaks the stored clock values.
