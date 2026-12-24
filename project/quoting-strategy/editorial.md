## Approach

Each instrument needs three things: a position, the cash so far, and the last quotes you returned. `quote` then follows the steps in the description.

The order of the steps matters:

- **The tolerance comes before the limit in step 6.** A price that was safe a moment ago may now be at or beyond the other side of the market. If you limit the price first, and then keep an old one, you can cross the spread and pay it instead of earning it.
- **What you remember is the final quote.** That's the order in the market. If you remember the price from step 4 instead, the comparison is with an order that doesn't exist.
- **No quotes also counts as a last quote.** When the book becomes invalid, your orders are cancelled and their place in the queue is lost. Returning to the old price later would gain nothing, so the memory is cleared.

## Rounding

`static_cast<Price>(x)` rounds towards zero. For positive prices that's the same as `std::floor`, which is why the bug survives most tests. For a price of -3.5 it gives -3, a bid that's too high. Prices below zero do occur: spreads between futures often have them, and so did crude oil in April 2020.

## Why these formulas

**The fair price.** Suppose the bid is 100 x 30 and the ask is 104 x 10. The 10 lots on offer will probably run out before the 30 lots bid for, so the next price is more likely to be higher. The formula gives 103, nearer the ask. If you swap the weights, you get 101, and lean the wrong way each time.

**The skew.** With 45 lots, the centre moves by 0.9 ticks. The ask gets more attractive and the bid less so. That brings the position back towards 0, without paying the spread to close it. The Avellaneda-Stoikov model reaches a similar rule from theory, where the skew grows with volatility and with the time left.

## Complexity

Constant time for every call, with no allocation. A few multiplications and one division take some nanoseconds. A system in a real hurry would keep the fair price in integers, scaled up, and avoid the division.

## Trade-offs

The tolerance trades accuracy for queue position. With a tolerance of 1, a quote can be a whole tick from where the model wants it. That's cheap when the queues are long, and expensive when the spread is one tick wide.

`max_position` is checked here and again in the order manager. The strategy's limit shapes its quotes. The order manager's is a safety net that doesn't trust the strategy, so it should hold even when this code is wrong.

## Follow-up questions

- **You keep being filled just before the price moves against you. Why, and what would you do?** That's adverse selection: the people who trade with you know something, or are faster. Quote wider, react faster, cancel when the imbalance turns, or stop quoting around news.
- **How would you choose `half_spread`?** Start from the expected loss after a fill, measured from your own fills some seconds later, plus fees. Then widen it with volatility.
- **What should `mark` be?** The middle price is usual. Marking a large position there is optimistic, since closing it means crossing the spread. A careful risk system marks a long position at the bid and a short one at the ask.
- **How would you test it before trading?** Replay recorded data with a model of your place in the queue. Without one, a backtest fills you too often, and at just the right moments.
