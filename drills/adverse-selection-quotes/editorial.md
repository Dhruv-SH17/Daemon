The ask must be the expected value **given that someone buys**. If the value is high, a buy has probability `i + (1 - i)/2 = (1 + i)/2`. If it's low, `(1 - i)/2`. So each buy multiplies the odds on `high` by `(1 + i)/(1 - i)`, and each sell divides them by the same amount.

That gives a neat result: only the **net** number of buys matters, and the ask is simply the fair value after one more buy.

**The numerical trap.** If you store the probability itself, then a long enough run of buys rounds it to exactly 1. With half the traders informed, that takes fewer than 40. From then on, no number of sells can bring it back. Storing the net count, or the logarithm of the odds, keeps the information.

The spread is widest when you're least sure, and closes as the trades reveal the answer. It exists even though the market maker has no costs and wants no profit. This is the Glosten-Milgrom model.

**Say it aloud:** "I quote the value conditional on being hit. The spread pays for the trades where the other side knows more than I do."
