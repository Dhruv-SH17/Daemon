The events arrive in time order, so a list of their times is already sorted. A sorted list answers "how many after this moment?" with one binary search.

| Operation | Cost |
|---|---|
| `record` | O(1) on average: each event is added once and removed once |
| `count` | O(log n) |
| Memory | 8 bytes for each event in the longest window |

**What can be forgotten?** It's tempting to drop everything outside the window you've just been asked about. But the next question can have a longer window. Only an event older than `longest` can never matter again.

**The edge.** "The last 10" has to include one end of the window and not the other, or two windows side by side would count an event twice. Here an event exactly 10 old is out, which is what `upper_bound(now - window)` gives.

**Say it aloud:** "I'm keeping every event for as long as it could matter. That's exact, and it's fine for a few hundred thousand. The memory grows with the traffic, so that's the first thing to break if we get busier."

**Follow-up: what if there were only ever one window?** Then drop everything outside it, and the answer is the size of the queue. No search is needed.
