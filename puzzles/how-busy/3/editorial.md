**Two ideas to rule out first.** Keeping all the summaries and adding up their answers would be right, and even within 10%. But a hundred summaries don't fit in the space of one.

The next idea is to take level 5 from every machine, put the times together, and keep the newest 21. It looks right for one machine and fails for many. In the last part, only one group was in doubt, the one at the edge of the window. Here **every machine** has a group in doubt. A hundred machines that saw 20 events each have nothing at all at level 5, though together they saw 2,000 events. The proof counted on one numbering of all the events, and there's no such numbering across machines.

**So go back to the events.** The class already turns a history into 8 KB with a guarantee. What it needs is a history, in time order. We don't have the real one, but each summary is a rough copy: "32 events, between these two times". Write out all those groups, sort them by time, and record them into an empty counter.

Two details matter.

- **Where in its span does a group go?** Put it all at the newer end and a window that cuts the span counts the whole group. Half at each end is wrong by half the group at most, which is the same error as `count` made.
- **How do you record a million events at one time?** Not one by one. At level i, they leave a time for each multiple of 2^i between the old total and the new one, and only the last 21 of those matter. So a group costs at most 40 levels of 21 steps, whatever its size.

**How far out can it be?** The errors come in two layers.

1. The rough copy of each machine gives a count within 5% of the truth for any window, by the same argument as before. Add up numbers that are each within 5%, and the total is within 5%.
2. The new counter is within 5% of the copy it was given.

Together that's 1.05 x 1.05 = 1.1025, so **about 10%**. The limit was 25%, because a counter that only just meets 10% gives 1.1 x 1.1 = 1.21, or 21%.

**Costs.** At most 840 times from each machine, so under 200,000 groups for a hundred machines, and one sort. It doesn't depend on how many events there were.

**Say it aloud:** "I'm treating each summary as a slightly wrong history, and summarising the histories again. The errors multiply once, and they don't grow with the number of machines."

**Follow-up: what if merged counters get merged again?** Each layer multiplies the error by another 1.05. Ten layers would be over 60%. So merge everything at once if you can, make a shallow tree if you can't, or keep more times at each level.

**Follow-up: what if the clocks disagree by a millisecond?** Then any count is uncertain by the events within a millisecond of the edge. Long windows hardly notice. For very short ones, the answer has little meaning, and it's better to say so.
