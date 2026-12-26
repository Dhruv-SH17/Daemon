A fill of 10^12, one share at a time, is hours of work. A faster loop won't save it. So ask which of those decisions are really decisions.

**Deal a few by hand.** With weights 5, 3 and 2, deal ten shares. The clients have exactly 5, 3 and 2, and nobody is ahead or behind. The eleventh share is the same problem as the first.

That's true from any starting point, not just the beginning. Give out as many shares as the total weight W, and each client's ideal grows by exactly their weight, a whole number. So **if you hand everyone their weight, they're exactly as far ahead or behind as they were**. There's nothing to decide. If the totals were fair before, they still are.

So divide the fill by W. The whole rounds are one multiplication for each client. The remainder is less than W, at most 9,999 shares, and is dealt as before.

**The remainder carries on from where you were.** It's tempting to split it by itself, since it's small. But then fills of one more than a whole round favour the same client every time, and you're back at the first complaint.

**Watch the size of the numbers.** `filled * weight` was harmless when a day was 100,000 shares. At 10^15 shares and weights near 10^4 it gets to 10^19, and `std::int64_t` stops at about 9.2 x 10^18. You can use `__int128`, or notice that whole rounds don't affect any decision, and take them off the totals. Then nothing is ever more than about 10^8.

**Costs.** At most W x n steps for a fill, so 10^6 here, whatever its size. A heap would bring that down, but there's no need.

**Say it aloud:** "After a full round of the weights, everyone is exactly where they started. So I can skip all the full rounds, and only deal the remainder."

**Follow-up: what if the weights add up to a thousand million?** Then a remainder is too big to deal as well, so jump straight to the end of the fill.

1. Work out each client's ideal total after the fill, and round it down. Bring everyone up to that, except those who already have more.
2. Fewer shares are left than there are clients. Consider the clients who are still below their ideal, and give them one each, in the order that their next share is due.

That's one sort for each fill, whatever the fill and the weights. If you did this in the last part, you had nothing to change in this one, apart from the size of the numbers. It relies on the same earliest-deadline argument, and it's the largest remainder idea again, with a different order for the leftovers.
