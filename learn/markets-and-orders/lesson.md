You don't need to be a trader to get a developer job at a trading firm. You do need the vocabulary, because every design question uses it. This lesson assumes that you know nothing about finance.

## What is traded

An **instrument** is anything that you can trade. The main ones are:

- **Stock** (or share, or equity): a small part of a company. If it's worth more later, you gain.
- **Future**: an agreement to buy or sell something at a fixed price on a fixed future date. There are futures on oil, wheat and stock indices.
- **Option**: the right, but not the obligation, to buy or sell at a fixed price. [Options basics](/learn/options-basics) covers these.
- **ETF** (exchange-traded fund): a share in a basket of other things, such as 500 stocks, that trades like a single stock.

An **exchange** is where buyers and sellers meet. In practice it's a computer in a data centre that receives orders and matches them. A firm can also trade through other **venues**, and the same stock is often traded on several at once.

## Bid, ask and spread

At any moment, there are people offering to buy and people offering to sell:

```text
           price    quantity
ASK        10.03    400        people willing to sell
ASK        10.02    100        <- best ask: the cheapest seller
------------------------------ spread = 0.02
BID        10.00    300        <- best bid: the highest buyer
BID         9.99    500        people willing to buy
```

- The **bid** is a price at which someone will buy from you. If you sell now, you get the bid.
- The **ask** (or offer) is a price at which someone will sell to you. If you buy now, you pay the ask.
- The **spread** is the ask minus the bid. Here it's 0.02.
- The **mid** is halfway between: 10.01. It's a simple estimate of what the thing is worth.

Buy at 10.02 and sell straight back at 10.00, and you've lost 0.02 a share. So **crossing the spread** costs you half of it each time, measured from the mid.

The list of all waiting orders is the **order book**. The quantity waiting at a price is its **size** or depth. A market is **liquid** if spreads are small and sizes are large, so that you can trade without moving the price.

Prices move in steps called **ticks**. For most US stocks the tick is 1 cent.

## Orders

A **limit order** says "buy 100 at 10.01 or better". Better means lower for a buyer and higher for a seller. If someone is already selling at 10.01 or less, it trades at once. If not, it **rests** in the book until someone trades with it, or you cancel it.

A **market order** says "buy 100 now, at whatever price". It always wants to trade, and it can get a bad price: once the best level runs out, it takes the next one, and the next. That's called **sweeping** the book. The difference between the price you expected and the average that you got is **slippage**.

Using the book above, a market order to buy 300 gets 100 at 10.02 and 200 at 10.03:

```text
(100 * 10.02 + 200 * 10.03) / 300 = 10.0267
```

Orders can carry an instruction about how long they last:

| Type | Meaning |
|---|---|
| Day | Rest until the end of the day |
| IOC (immediate or cancel) | Trade what you can now, and cancel the rest |
| FOK (fill or kill) | Trade the whole quantity now, or nothing |
| Post-only | Rest in the book. If it would trade at once, reject it (some venues adjust the price instead) |

A **fill** is a report that some or all of your order has traded. A **partial fill** means that some is left.

## Makers and takers

The order that was waiting is the **maker**, because it made liquidity. The order that arrived and traded with it is the **taker**. The trade happens at the maker's price.

Many venues charge takers more. Some even pay makers a small amount, a **rebate**. Fees are often a fraction of a cent per share, but so is the profit on a typical fast trade, so they decide which strategies work.

Most exchanges rank resting orders by **price-time priority**: the best price first, and at the same price, the earliest first. So being early in the queue is valuable. A few products use **pro rata** matching instead, which shares each trade among all the orders at that price, in proportion to their size.

## Positions and P&L

Your **position** is how much you hold.

- **Long** 100: you own 100. You gain if the price rises.
- **Short** 100: you sold 100 that you didn't own, usually by borrowing them. You must buy them back later, so you gain if the price falls.
- **Flat**: you hold nothing.

**P&L** is profit and loss. It has two parts. **Realised** P&L comes from trades that closed a position, so it's fixed. **Unrealised** P&L is what you would make if you closed the rest now, at the current price. Valuing a position at the current price is called **marking to market**.

Example: you buy 100 at 10.00, then sell 40 at 10.05. You've realised 40 x 0.05 = 2.00. The other 60 are marked at the mid, say 10.03, so there's 1.80 unrealised. Total: 3.80.

A quick check always works: **total P&L = cash + position x price**. Here cash is -1,000 + 402 = -598, and 60 x 10.03 = 601.80. The sum is 3.80.

Small price changes are quoted in **basis points** (bp). 1 bp is 0.01%, so 100 bp is 1%.

## Averages and bars

**VWAP** is the volume-weighted average price: the total money traded, divided by the total quantity. A large trade counts for more than a small one. It's used to judge how well a big order was carried out.

A **bar** summarises a period, such as one minute, by its first, highest, lowest and last prices (open, high, low, close) and its volume.

## A trading day

Many stock exchanges open and close with an **auction**: orders collect for a while, then all trade at the single price that matches the most shares. In between is **continuous trading**, with an order book as above. The close is often the busiest moment of the day.

After a trade, money and shares actually change hands later. That's **settlement**. For US stocks it's one business day after the trade, known as T+1.

## Common mistakes

- **Mixing up the sides.** If you trade at once, you buy at the ask and sell at the bid. Whoever crosses the spread gets the worse price.
- **Thinking that the last trade price is the price now.** It may be old. Look at the bid and ask.
- **Thinking that a market order trades at the best ask.** Only the first part does, if it's larger than the size there.
- **Storing prices in floating point.** 1.15 * 100 comes out just below 115, so a cast to an integer gives 114. Store whole ticks.

## In an interview

You won't be asked for definitions so much as expected to use them. You might be told "the book is 300 at 10.00 bid, 100 at 10.02 offered. I send a buy for 250 at 10.03, IOC. What happens?" Work through it level by level, say each fill, and then say what happens to the rest.

A useful sentence: "The resting order sets the price, and the incoming order pays the spread."
