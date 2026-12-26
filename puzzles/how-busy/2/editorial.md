**Start from what you're allowed to get wrong.** Ten per cent of the count. If the window holds 20 events, you can miss 2. If it holds a million, you can miss 100,000. So the detail you need depends on how many events are between now and the edge of the window. Recent events need care, and old ones hardly any.

**Then look at where the doubt is.** Suppose you divide the past into groups, and keep only the time at which each one ends. For most groups you know whether they're in or out. The one exception is the group that the edge of the window cuts through. So the error is at most the size of one group, and that group may be big only if there are many events after it.

That gives the shape: groups that get bigger as you go back, each no more than a small share of everything after it.

**Why not slices of time?** They're the obvious choice, and they fail in two ways.

- With 500 equal slices of a day, each is almost three minutes long. A question about the last second can't be answered.
- Slices that widen with age fix that, but not bursts. If 100,000 events came in one nanosecond, and the window starts in the same slice just after them, they're all in doubt, and the true count may be 3.

The size of a group has to be a number of **events**. Then a burst is spread over many groups, however short it was.

**A simple way to keep them.** Number the events from 1. Level 0 keeps the times of the last 21 events, level 1 the last 21 with an even number, level 2 the last 21 that divide by 4, and so on. Each is a ring buffer. To answer, use the finest level that has a time outside the window, or that has never thrown anything away.

**Why it's within 10%.** Say that level i answers, where i is above 0.

1. Level i narrows the first event in the window down to 2^i neighbours, so taking the middle is wrong by at most half of 2^i.
2. Level i - 1 couldn't answer, so all 21 of its times are inside the window. They're 2^(i-1) events apart, so the window has more than 20 x 2^(i-1) events.
3. Divide: 2^(i-1) / (20 x 2^(i-1)) is 1/20, or **5%**.

Level 0 is exact, which covers all the small counts. If you return one end of the range instead of the middle, the error is up to 10%, which still passes.

**Costs.** 40 levels of 21 times is 6,720 bytes, and that's enough for well over 10^12 events. `record` touches two levels on average, since half the events stop at the first, a quarter at the second, and so on. `count` looks at 840 times at most.

Another design with the same idea keeps a list of groups, each with a size and an end time. When there are too many of one size, the two oldest join into one of twice the size. It's known as an **exponential histogram**.

`longest` no longer does anything. The memory limit does the forgetting.

**Say it aloud:** "The error comes only from the group at the edge. I keep every group at a twentieth of what's newer than it, so the error can't be more than that, and doubling the sizes makes the memory logarithmic."

**Follow-up: could you be exact in fixed memory?** No. If any window can be asked about, exact answers would let you work out the time of every event, so you'd have to be storing all of them.
