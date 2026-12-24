The expected value of a bet is what it's worth on average. Every trade, quote and interview game comes down to it. Two ideas do most of the work: expectations always add, and a game that you can leave is solved backwards.

## The average, weighted

Multiply each value by its probability and add up:

```
E[X] = sum of value × probability
```

A fair die has `E = (1 + 2 + 3 + 4 + 5 + 6) / 6 = 3.5`. It never lands on 3.5, but the average of many rolls gets close.

If a game pays you the roll in pounds and costs £3 to play, its expected profit is 50p. The **fair price** is £3.50, where neither side gains on average.

For a function of X, apply it first: `E[X²]` for a die is `91/6 = 15.17`, not `3.5² = 12.25`. A payoff that curves upwards is worth more than its value at the average. That's the reason options have value, as you'll see in [Options basics](/learn/options-basics).

## Expectations add, always

```
E[X + Y] = E[X] + E[Y]
```

This is **linearity of expectation**. It holds even when X and Y affect each other. That's what makes it so powerful: you never have to work out the joint behaviour.

Use it with **indicators**. An indicator is 1 if something happens and 0 if not, so its expected value is just the probability of that thing. To find an expected count, write the count as a sum of indicators.

*Example.* A deck of 52 cards is shuffled, and you compare it with another deck, card by card. How many positions match on average? Each position matches with probability 1/52, and there are 52 positions, so the answer is exactly 1. The matches aren't independent, and it doesn't matter.

*Example.* How many different faces do you see in 4 rolls of a die? Face 1 appears at least once with probability `1 - (5/6)^4 = 0.518`. There are 6 faces, so the average is `6 × 0.518 = 3.11`.

## Waiting times

If something happens with probability `p` on each try, the expected number of tries until the first success is `1/p`. You can prove it with the trick from [Conditional probability](/learn/conditional-probability), an equation that refers to itself. You always use one try, and with probability `1 - p` you're back where you started:

```
E = 1 + (1 - p) × E     so     E = 1/p
```

**The coupon collector.** Each packet holds one of 4 toys at random. How many packets until you have all 4? Split the wait into stages. When you have `k` toys, the next packet is new with probability `(4 - k)/4`, so that stage lasts `4/(4 - k)` packets on average. Now add:

```
4/4 + 4/3 + 4/2 + 4/1 = 8.33
```

For `n` types, it's `n × (1 + 1/2 + ... + 1/n)`, about `n × (ln n + 0.58)`. The last few take most of the time.

**Symmetry of gaps.** Shuffle a deck and turn cards over until the first ace. The 4 aces split the other 48 cards into 5 gaps. By symmetry, all 5 have the same average length, `48/5 = 9.6`. So the first ace turns up at card 10.6 on average.

## When to stop

You roll a die and may take its value, or roll again and be forced to take the second one. A second roll is worth 3.5, so keep 4, 5 or 6 and reroll 1, 2 or 3:

```
value = 1/2 × 5 + 1/2 × 3.5 = 4.25
```

What if you're allowed three rolls? **Work backwards.** After the first roll, the rest of the game is the two-roll game, worth 4.25. So keep only 5 and 6:

```
value = 2/6 × 5.5 + 4/6 × 4.25 = 4.67
```

This is **backward induction**: find the value of the last stage, then use it to decide the stage before. The rule at each point is the same. Compare what you have with the value of carrying on, and take the larger.

Two variations come up. If each extra roll costs something, subtract the cost from the value of continuing. If the game has no fixed end, look for the point where stopping and one more go are worth the same, then check that you'd never want to continue past it.

*Example.* You may roll as often as you like, but each roll costs £1, and you're paid only the last one. Suppose the game is worth `v` before you pay for a roll. You keep any roll above `v`. Guess that means 4, 5 and 6: `v = -1 + 1/2 × 5 + 1/2 × v`, so `v = 3`. At exactly 3 you don't care, so the guess is consistent.

## Common mistakes

- **Assuming that `E[XY] = E[X] × E[Y]`.** That needs X and Y to be uncorrelated, and independence is enough. Only sums are free.
- **Assuming that `E[1/X] = 1/E[X]`, or `E[X²] = E[X]²`.** Average the payoff, not the input.
- **Adding value for choices you don't have.** Read the rules: can you go back to an earlier roll, or only keep the last?
- **Taking expectation as the whole story.** A bet with a good average can still ruin you, which is the subject of [Betting games](/learn/betting-and-market-making-games).

## In an interview

For "how many on average", reach for indicators at once. For "how long until", write the equation that refers to itself. For "you may stop", work backwards from the end. Say the decision rule before the number: "One more roll is worth 4.25, so I'd keep a 5 or a 6 and reroll the rest." Then check that the answer is sensible. A choice can't make a game worth less, so 4.67 with three rolls must be at least 4.25.
