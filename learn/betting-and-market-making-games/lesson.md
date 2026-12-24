Many interviews include a game: here are some dice, make me a market. The interviewer is watching whether you find the fair value, size your bets sensibly, and learn from what the other side does. This lesson uses [Expected value](/learn/expected-value) and Bayes from [Conditional probability](/learn/conditional-probability).

## Odds and break-even

"3 to 1" means that you win £3 for each £1 you risk. If the chance of winning is `p`, the expected profit per £1 is `3p - (1 - p)`. It's zero at `p = 1/4`. In general, odds of `b` to 1 break even at:

```
p = 1 / (b + 1)
```

So at 3 to 1 you need better than 25%, and at even money better than 50%. The gap between your probability and the break-even one is your **edge**.

Decimal odds include your stake: 4.0 is the same as 3 to 1. If two bookmakers disagree enough that the break-even probabilities of all the outcomes add up to less than 1, you can bet on everything and win whatever happens. That's **arbitrage**.

## How much to bet

You have £100 and a coin that lands heads 60% of the time, at even money. How much do you bet on heads? If you only cared about the average, you'd bet everything each time, and sooner or later you'd lose it all.

Wealth multiplies, so what matters over many bets is the average **growth rate**. If you bet a fraction `f` of your wealth each time, at odds of `b` to 1:

```
growth per bet = p × ln(1 + b × f) + (1 - p) × ln(1 - f)
```

This is highest at the **Kelly fraction**:

```
f = (b × p - (1 - p)) / b = expected profit per £1 / odds
```

At even money it's just `2p - 1`. For the 60% coin, `f = 0.2`, so bet £20 of the £100.

| Fraction | Growth per bet | Typical wealth after 100 bets, from £100 |
|---|---|---|
| 10% (half Kelly) | 1.50% | £450 |
| 20% (Kelly) | 2.01% | £749 |
| 40% (double Kelly) | -0.24% | £78 |

At double Kelly, the *average* wealth is still enormous. But it's carried by a few very lucky runs, while the typical player loses. Notice also that half Kelly keeps three quarters of the growth, with half the size of swings. As you rarely know `p` exactly, betting less than Kelly is the sensible answer.

If the edge is negative, the right bet is zero.

## Making a market

To make a market is to quote two prices: a **bid**, where you'll buy, and an **ask** or offer, where you'll sell. "6.5 at 7.5" means that you'll buy at 6.5 or sell at 7.5, and the other side chooses.

Suppose that the contract pays the sum of two dice.

1. **Find the fair value.** It's 7.
2. **Choose a width.** The more uncertain you are, and the more the other side may know, the wider you quote. With dice that nobody has seen, 6.9 at 7.1 is fine.
3. **Learn from the trade.** If they buy at 7.5, ask why. If they might have seen a die, the fair value has gone up, so your next quote must too.
4. **Manage your position.** If you've sold and don't want to sell more, move **both** prices up a little. You become more likely to buy than to sell. This is called skewing.

If the value depends on something you can't compute, such as the number of petrol stations in London, estimate it, then quote a range that reflects how unsure you are. When they trade, move by a meaningful amount.

## Adverse selection

The people who most want to trade with you are the ones who know that your price is wrong. That cost is **adverse selection**.

*Example.* A share is worth 90 or 110, equally likely. Of the traders who arrive, 30% know which, and trade the right way. The other 70% buy or sell at random. You must quote one share each way. Where do you break even?

If it's worth 110, the next trader buys with probability `0.3 + 0.35 = 0.65`. If it's worth 90, only `0.35`. So someone buying is evidence, and Bayes gives `P(110 | buy) = 0.65`. The value **given that they buy** is:

```
ask = 0.65 × 110 + 0.35 × 90 = 103       and by symmetry, bid = 97
```

The spread of 6 isn't greed. It's exactly what you need to win from the uninformed to pay for your losses to the informed. After one buy, your new fair value is 103, and you quote around that. This is the Glosten-Milgrom model, and you'll code it in the second drill. [Market making and risk](/learn/market-making-and-risk) takes it further.

## The winner's curse

The same effect appears in auctions. Ten people estimate the value of a jar of coins and bid. Even if the estimates are right on average, the winner is the one who guessed highest, who has probably guessed too high. Ask what the value is **given that you won**, and bid lower than your estimate. The more bidders there are, the more careful you need to be about your own number.

The rule that joins all of this: before you accept or offer a trade, ask what it tells you that the other side said yes.

## Common mistakes

- **Quoting around the old value after a trade.** A second buyer at the same price is your fault, not bad luck.
- **Betting big because the edge is big.** Size depends on the odds as well.
- **Quoting so wide that nobody would trade.** The interviewer will ask you to tighten. Do it, and say what makes you uncomfortable.
- **Forgetting your position.** Keep your total position and cash written down.

## In an interview

Say the fair value first and how you got it, then the quote: "Fair is 7, and I'm 6.5 at 7.5, one lot each way." After each trade, say what you learned: "You bought, so I think you know something. I'm now 7 at 8." Being clear, quick and consistent matters more than the perfect price.
