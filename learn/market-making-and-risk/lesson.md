A **market maker** always offers to buy and always offers to sell. Many of the firms that hire quant developers do this. If you know how they make money, and how they lose it, you'll understand why their systems look the way they do.

You need [Markets and orders](/learn/markets-and-orders) for the terms. The interview games are in [Betting and market-making games](/learn/betting-and-market-making-games).

## The basic trade

Suppose that a stock is worth about 100.00. You bid 99.99 for 100 shares, and offer 100 at 100.01. Someone sells to you at 99.99, and later someone else buys from you at 100.01. You've made 0.02 on each of 100 shares: 2.00. You had no view on the price. You were paid for being there.

Your **edge** on each trade is the distance between your price and the fair one. Here it's 0.01 per share, half the spread. Edges are tiny, so the business depends on doing it many times and losing little when you're wrong.

Two things can go wrong.

## Problem 1: adverse selection

The people who trade with you choose when. Some know something that you don't. They buy from you just before the price goes up, and sell to you just before it goes down.

Suppose that you earn 0.01 per share on every trade. On 80% of trades, the price then does nothing in particular. On the other 20% it moves 0.06 against you.

```text
average = 0.01 - 0.20 * 0.06 = -0.002 per share
```

You lose money, although 80% of your trades are good ones. This is **adverse selection**. To quote at all, the spread must be wide enough to cover it.

It's also why speed matters. When news arrives, your old quotes are wrong. Either you cancel them first, or someone faster trades with them. That's being **picked off**.

You measure it with a **markout**: your profit on each fill, using the mid price some time after it, such as one second. If your average markout falls below zero as the time grows, the people you trade with know more than you.

## Problem 2: inventory

Buyers and sellers don't arrive in turn. If ten people sell to you in a row, you're long 1,000 shares. A fall of 0.50 then costs 500, as much as you'd earn on 50,000 shares. The position that you've built up is your **inventory**.

The answer is to **skew** your quotes. When you're long, lower both of them:

```text
flat:          bid 99.99     ask 100.01
long 1,000:    bid 99.97     ask  99.99
```

Your ask is now attractive, so you'll probably sell. Your bid isn't, so you probably won't buy more. You give up a little edge to reduce the risk. You also set a limit: at the maximum position, stop quoting on the side that would add to it.

## Where is fair?

The mid is only a starting point. If 900 are waiting to buy at 100, and only 100 to sell at 101, the price is more likely to go up. The **microprice** weights each price by the quantity on the other side:

```text
(100 * 100 + 101 * 900) / 1000 = 100.9
```

Real systems add more signals: related instruments, recent trades, the futures market. If an index future rises, the stocks in the index usually follow within microseconds to milliseconds.

## Measuring risk

- **Position** is what you hold. **Notional** is its value in money: quantity times price.
- **Gross** exposure adds up the size of every position. **Net** exposure lets longs and shorts cancel. Long 5 million of one stock and short 4 million of another is 9 million gross and 1 million net.
- **Volatility** turns a position into a typical loss. If you hold 1 million of a stock whose daily volatility is 2%, a typical daily move is 20,000.
- **Drawdown** is the fall from the highest P&L so far to now.
- **Sharpe ratio** is the average return above the riskless rate, divided by its standard deviation, usually over a year. If daily results are independent, the yearly Sharpe is the daily one times the square root of 252, about 16.

If you hold two positions with standard deviations *a* and *b* and correlation *c*, the variance of the total is `a² + b² + 2abc`. Independent risks partly cancel, so many small bets beat one large one.

## Pre-trade risk checks

A bug can send thousands of bad orders a second. So every order passes a set of checks before it leaves:

| Check | Catches |
|---|---|
| Maximum quantity and notional per order | An extra zero |
| Price within a band around the market | A price in the wrong units, or from a stale book |
| Maximum position, **counting orders that are still open** | A strategy that keeps buying because it hasn't seen its fills yet |
| Message rate | A loop that sends and cancels for ever |
| Duplicate order id | Sending the same order twice |
| Kill switch | Anything else |

The position check is the subtle one. If the limit is 1,000, you hold 600 and have 300 waiting to buy, then a new buy order for 200 must be refused. All of them could fill, which would make 1,100.

These checks are on the hot path of every order, so they must take nanoseconds: a few comparisons on data that's already in the cache, with no locks and no allocation. The checks should be separate from the strategy, so that a bug in one doesn't disable the other. In many markets, brokers are required by law to have them.

A **kill switch** cancels everything and stops new orders. It must work when the rest is broken, and it should be tested regularly.

## Common mistakes

- **Thinking that the spread is the profit.** What's left after adverse selection and fees is the profit.
- **Skewing the wrong way.** If you're long, quotes go down.
- **Checking the position without the open orders.**
- **Counting your P&L at your own prices.** Mark to the market's price.
- **Treating a refused order as an error to retry.** That turns a safety check into an endless loop.

## In an interview

You may be asked to "make me a market" on something uncertain. Give a bid and an ask around your estimate, wider if you're less sure. When the interviewer buys from you, raise your prices: they may know something, and you're now short.

For a design question, bring up the risk checks before you're asked. A good sentence: "I'd check the worst case, where every open order fills, and I'd keep that total up to date as orders are sent, filled and cancelled, so the check is one comparison."
