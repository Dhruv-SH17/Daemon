A random walk is a position that moves by chance, one step at a time. It's the simplest model of a price, a bankroll or an inventory. Questions about it look hard, but nearly all yield to one method: write an equation for each state, then solve. You met that trick in [Conditional probability](/learn/conditional-probability).

## Look one step ahead

You have £2 and bet £1 at a time on a fair coin. You stop at £0 or £5. What's the chance of reaching £5?

Let `h(i)` be the chance of success from £i. After one flip you're at `i - 1` or `i + 1`, and the game goes on from there:

```
h(i) = 1/2 × h(i - 1) + 1/2 × h(i + 1)       h(0) = 0, h(5) = 1
```

Each value is the average of its neighbours, so `h` is a straight line: `h(i) = i/5`. From £2, it's 2/5.

This is **gambler's ruin**. For a fair game with an upper limit of `N`:

```
P(reach N before 0) = i / N
expected number of steps = i × (N - i)
```

The first result also follows from fairness. The game is fair, so your expected final wealth is what you began with: `N × P = i`.

The second result comes from `T(i) = 1 + 1/2 × T(i - 1) + 1/2 × T(i + 1)`, with `T = 0` at both ends. You can check that `i × (N - i)` satisfies it. From £2 it's `2 × 3 = 6` flips.

## With an edge

Now suppose that you win each step with probability `p` and lose with `q = 1 - p`. The same equation has this solution:

```
P(reach N before 0) = (1 - (q/p)^i) / (1 - (q/p)^N)       if p isn't 1/2
```

With £10, a target of £20 and `p = 0.49`, `q/p = 1.041`, and the chance is 40%. With £100 and a target of £200, it's under 2%. A small disadvantage becomes near certainty over a long game, and a small advantage does too.

If `p > 1/2` and there's no target, let `N` grow. The bottom tends to 1, so the chance of **ever** going broke is `(q/p)^i`.

For the expected number of steps, use the average movement. Each step moves you by `p - q` on average, so `E[steps] × (p - q) = E[final position] - i`.

## Markov chains

A **Markov chain** is a set of states with fixed probabilities of moving between them, where the next state depends only on the current one. The history doesn't matter. The skill is choosing states that hold just enough information.

For **waiting times**, write one equation for each state: `E(state) = 1 + average of E over the next states`, with 0 at the target.

*Example.* How many flips of a fair coin until you see HH? The states are "nothing useful yet" (`A`) and "the last flip was H" (`B`):

```
A = 1 + 1/2 × B + 1/2 × A
B = 1 + 1/2 × 0 + 1/2 × A
```

The first gives `A = 2 + B`. Put that in the second: `B = 1 + 1 + B/2`, so `B = 4` and `A = 6`.

Now try HT. Once you have an H, another H does no harm, because you still have an H. So `B = 1 + 1/2 × B = 2`, and `A = 2 + B = 4`.

HH and HT are equally likely in any two flips, yet HH takes longer to turn up. A failed attempt at HH loses all progress. Another way to see it is that HHs come in clumps, as HHH contains two. The long-run rate is the same, so the gaps between clumps must be longer.

There's a shortcut for a fair coin. For each length `k` where the pattern's first `k` letters equal its last `k`, add `2^k`. The whole pattern always counts:

- HT: only the whole, so `4`.
- HH: the whole and "H", so `4 + 2 = 6`.
- HTHT: the whole and "HT", so `16 + 4 = 20`.

## The long run

Leave a chain running, and the share of time spent in each state usually settles down. This is the **stationary distribution**. For two states, balance the flow: the traffic from A to B must equal the traffic back.

*Example.* A queue is empty or busy. Each second, an empty queue turns busy with probability 0.2, and a busy one empties with probability 0.6. If `b` is the share of time busy, `(1 - b) × 0.2 = b × 0.6`, so `b = 1/4`.

For a random walk on a graph where each neighbour is equally likely, the share of time at each point is proportional to its number of neighbours.

## Use symmetry to shrink the chain

An ant walks at random along the edges of a cube. It has 8 corners, but only the **distance** from the target matters, so there are 4 states: 3, 2, 1 and 0. Always look for states that behave alike before writing equations. For bigger chains, let the computer solve them: the drill for this lesson does so.

## Common mistakes

- **Saying that all patterns of the same length take equally long.** They have the same probability at a fixed place, but different waiting times.
- **Forgetting the 1 for the step you just took.**
- **Falling back too far.** When you're waiting for HHH, a T sends you back to the start. But when you're waiting for HHT and have HH, another H costs nothing: you still have HH.
- **Forgetting that a fair walk is slow.** After `n` steps it's typically about `sqrt(n)` from the start, not `n`.

## In an interview

Draw the states as circles with arrows before you write any algebra. Say what each state remembers. Then write one equation for each, and simplify with symmetry. A good sentence is: "I only need to know how much of the pattern I've matched, so there are three states, and the last one is the finish."
