Sweep through the events with a stack. The gap since the previous event belongs to the function on top of the stack, whatever kind of event ends it. Then push or pop. That one rule handles nesting, recursion and unfinished traces, in O(n) time.

The tempting alternative is to subtract child time on each exit. It works, but it loses functions that are still open and needs more bookkeeping.

[LeetCode 636](https://leetcode.com/problems/exclusive-time-of-functions/) is the same idea, with awkward inclusive end times.
