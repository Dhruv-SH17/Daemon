Trading is about changing your mind by the right amount when news arrives. Conditional probability is the arithmetic of doing that. It's also where intuition fails most often, so interviewers like it. This lesson builds on [Counting](/learn/counting).

## Shrink the world

`P(A | B)` means the probability of A **given that** B happened. Throw away every outcome where B is false, then ask what fraction of the rest has A:

```
P(A | B) = P(A and B) / P(B)
```

Roll two dice. Given that the sum is 9, what's the chance that one of them is a 6? The world has shrunk to `(3,6) (4,5) (5,4) (6,3)`. Two of the four contain a 6, so it's 1/2.

Turn the formula round and you get the **chain rule**: `P(A and B) = P(B) × P(A | B)`. The chance that two cards from a deck are both aces is `4/52 × 3/51`.

A and B are **independent** if knowing one says nothing about the other: `P(A | B) = P(A)`. Then, and only then, `P(A and B) = P(A) × P(B)`.

## Split into cases

If a hidden fact decides the odds, average over it. This is the **law of total probability**:

```
P(A) = P(B) × P(A | B) + P(not B) × P(A | not B)
```

A drawer has a fair coin and a coin with two heads. Pick one at random and flip it. `P(heads) = 1/2 × 1/2 + 1/2 × 1 = 3/4`.

## Bayes' theorem

Now go backwards. You saw heads. How likely is it that you hold the two-headed coin?

```
P(double | heads) = P(double) × P(heads | double) / P(heads) = (1/2 × 1) / (3/4) = 2/3
```

That's Bayes' theorem. There's a faster way to do it in your head, using **odds**. Odds of 2:1 mean a probability of 2/3.

```
new odds = old odds × likelihood ratio
likelihood ratio = P(evidence | yes) / P(evidence | no)
```

The coin starts at 1:1. Heads is twice as likely with the double coin, so the odds become 2:1. Another head makes them 4:1, a probability of 4/5. A third makes them 8:1. Independent evidence simply multiplies.

## Base rates

A fault affects 1 server in 1,000. A test catches 99% of faults, and wrongly flags 2% of healthy servers. A server is flagged. Is it faulty?

Count 100,000 servers. 100 are faulty, and 99 of those are flagged. Of the 99,900 healthy ones, 1,998 are flagged. So the chance is `99 / (99 + 1,998) = 4.7%`.

With odds, it's `1:999 × (0.99 / 0.02 = 49.5)`, or about 1 to 20. The test is good, but the fault is so rare that most alarms are false. The same thing happens to any trading signal that looks for rare events.

## How you learned it matters

Three doors hide one prize. You pick door 1. The host, **who knows where the prize is and always opens a losing door that you didn't pick**, opens door 3. Should you switch?

Yes. You were right with probability 1/3, and the host can always open a losing door, so that act says nothing about your own door. The remaining 2/3 sits on door 2.

If the host had opened a door **at random** and it happened to be empty, the answer would change to 1/2. That's evidence: it was more likely to happen if you were right to begin with. So always ask what else you might have seen. The process that produced the information is part of the information.

The same care applies to "at least one". A coin is flipped twice. If you're told "at least one was heads", then both are heads with probability 1/3, because HH, HT and TH remain. If you're told "the first was heads", it's 1/2.

## Races

A and B take turns to flip a coin, and the first to get heads wins. A goes first. Let `p` be A's chance of winning. A wins at once with probability 1/2. Otherwise B is now the one going first, so B wins with probability `p`:

```
p = 1/2 + 1/2 × (1 - p)     so     p = 2/3
```

Setting up an equation that refers to itself like this is the most useful trick in the whole track. You'll see it again in [Expected value](/learn/expected-value) and [Random walks](/learn/random-walks-and-markov-chains).

A shortcut follows: if each round ends in X with probability `x`, in Y with probability `y`, or else repeats, then X comes first with probability `x / (x + y)`. Rounds that repeat don't matter. For example, a die shows a 6 before it shows an odd number with probability `(1/6) / (1/6 + 3/6) = 1/4`.

That's how to get a fair result from a biased coin, too: flip twice, and repeat unless the flips differ. HT and TH are equally likely whatever the bias. It's the first drill.

## Common mistakes

- **Swapping the condition.** `P(flagged | faulty)` was 99%, and `P(faulty | flagged)` was 4.7%.
- **Ignoring the base rate.** Always write down the odds before the evidence.
- **Multiplying evidence that isn't independent.** Two signals built from the same price feed don't count twice.
- **Thinking that unseen draws matter.** If you don't look at the first card, the second is an ace with probability 4/52, the same as the first.

## In an interview

Name the events, write the prior odds, then multiply by the likelihood ratio. If you get stuck, imagine 1,000 cases and count. Check that the answer moved in the right direction. A good sentence is: "Before the signal it's 1 to 99. The signal is 19 times as likely if it's true, so now it's 19 to 99, or about 16%."
