## Approach

Plain Dijkstra keeps one number per site, the lowest latency. That's not enough here. The fastest way to reach a site may have used most of the budget, and only a slower, cheaper way can continue from there. So the state must be **(site, fee spent)**, and Dijkstra runs over those states.

That gives up to n x (budget + 1) states. Most can be skipped. States leave the heap in order of latency, so when a site comes out for a second time, it's no faster than before. It can only help if it's **cheaper**. Keep the lowest fee with which each site has come out, and skip anything that doesn't beat it. This is called dominance: one state is at least as good as another in every way.

Because the heap orders by latency and then fee, the first time the target comes out is the answer, including the tie-break.

## Details that catch people out

- **One best latency per site.** This is the usual wrong answer. The first example breaks it: with a budget of 100, the fast link to site 1 is a dead end.
- **Marking a site as visited when it first comes out.** That's the same mistake in another form.
- **Checking the budget at the end.** The fastest route overall may break the budget when a slightly slower one doesn't.
- **Large fees.** Drop any link that costs more than the whole budget. After that, `fee + l.fee` can't overflow.

## Complexity

Each site is expanded at most budget + 1 times, since its fee must fall each time. That's O(links x budget) pushes and O(links x budget x log(links x budget)) time in the worst case. In practice it's far less.

## Alternatives

A table `best[fee][site]`, filled in order of fee, also works. Each fee level needs care if there are free links, because they connect states within the level. If every fee is at least 1, it's a simple loop with no heap. For "at most k stops", that's Bellman-Ford with k + 1 rounds.

## Follow-up questions

- How do you return the route itself? Store finished states in a vector, each with the index of the one it came from, and walk back.
- What if fees aren't whole numbers, or the budget is huge? The dominance version still works, because it never uses the fee as an index. In theory the number of useful states can be exponential, since the general problem is NP-hard, but it's usually small.
- What if you want every good trade-off between latency and fee? Don't stop at the target. Record each time it comes out cheaper than before. That list is the Pareto front.
