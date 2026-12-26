**Find out why the client is right.** Take weights 8, 1 and 1, and fills of one share. The ideals are 0.8, 0.1 and 0.1, so the first client gets the share. That's fair. Then the same thing happens again, and again. After 100 fills the small clients should have 10 each, and they have none. The small errors all point the same way, and nothing remembers them.

So keep the totals, and make **those** fair.

**The obvious fix nearly works.** Split the running total by largest remainder, and hand out the difference from last time. Try it with weights 3, 3 and 1:

| Shares so far | Ideals | Split |
|---|---|---|
| 3 | 1.29, 1.29, 0.43 | 1, 1, 1 |
| 4 | 1.71, 1.71, 0.57 | 2, 2, 0 |

One more share arrived, and the third client has to give one back. This is the **Alabama paradox**. It was found when the United States was sharing out seats in Congress, and a larger house would have given Alabama fewer of them.

**So stop splitting, and start dealing.** If shares can't come back, the only decision is who gets the next one. Two things can go wrong, and each gives a rule.

- Someone gets too far ahead. So only consider clients who are **behind**: whose total is below their ideal, counting the new share. There's always at least one, because the ideals add up to one more share than has been given out.
- Someone falls too far behind. So among those, serve the one whose next share is **due first**. Client i is due share number k when their ideal reaches k. That happens in the order of `k / weight`.

**How close does that stay?** Always within one share. Here's why.

1. To stay within one share, a client's share number k must be given after their ideal passes k - 1, and by the time that it reaches k. That's a window of time, with a start and a deadline.
2. If shares could be cut up, giving everyone their exact fraction of every share would meet all of those windows, and use each share exactly once.
3. For jobs that each take one step, a timetable that works with fractions means that one exists with whole jobs. And serving the **earliest deadline first**, among the jobs that have started, finds one whenever it exists. Those are both standard results in scheduling.

You wouldn't be expected to prove step 3 on the spot. Say what you're relying on, and test it.

**Simpler rules.** Choosing whoever is furthest behind their ideal, in shares, also passes. With up to 30 clients it can be proved to stay under three. With more, the best proof we have only gives about 4.2 for 100 clients. The worst case that a long search found was about 2.4 shares behind, so three looks safe, but that's evidence, not a proof. Choosing the lowest `total / weight` doesn't pass: with one client of weight 9,901 and 99 of weight 1, all 99 get their first share before the large one gets a second.

**Costs.** O(n) for each share. For 100,000 shares and 100 clients, that's 10^7 steps in the whole day.

**Say it aloud:** "Each fill is fair and the day isn't, because the rounding always favours the same client. I'll keep running totals, and deal shares one at a time to a client who's behind."

**Follow-up: how would you test this?** Not against one right answer, because there are many. Check the properties after every fill: nothing negative, the sum is exact, and every total is close to its ideal. Include fills of one share, and one large client among many small ones.
