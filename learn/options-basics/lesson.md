Options appear in developer interviews for two reasons. Many firms trade them, and they make good small programming problems. You need the definitions, the payoff shapes, and one idea: some prices are linked so tightly that breaking the link gives away free money.

Read [Markets and orders](/learn/markets-and-orders) first if long, short, bid and ask are new to you.

## Calls and puts

An **option** is a contract that gives its owner a right, but not an obligation.

- A **call** is the right to **buy** at a fixed price.
- A **put** is the right to **sell** at a fixed price.

The words that go with it:

- The **underlying** is the thing you may buy or sell, such as a stock. Its current price is the **spot**, written *S*.
- The **strike**, *K*, is the fixed price.
- The **expiry** is the last day that the right exists. The time left, in years, is *T*.
- The **premium** is what the option itself costs.
- To **exercise** is to use the right.
- A **European** option can only be exercised at expiry. An **American** option can be exercised at any time until then. The names have nothing to do with where they trade.

The person who sells (or **writes**) the option receives the premium, and takes on the obligation.

## What it's worth at expiry

Take a call with a strike of 100. At expiry:

- If the stock is at 120, you use the call to buy at 100, and sell at 120. It's worth 20.
- If the stock is at 80, you'd be foolish to pay 100. You let it lapse, and it's worth 0.

That's the **payoff**:

```text
call payoff = max(S - K, 0)          put payoff = max(K - S, 0)

 value                                value
   |          /                         |\
   |         /                          | \
   |________/______ S                   |__\__________ S
            K                              K
```

**Profit** is payoff minus premium. If that call cost 5, you need the stock above 105 to make money. This is the **break-even** price. At 103 you should still exercise, because getting 3 back is better than nothing, although you've lost 2 overall.

The buyer can lose only the premium. The seller of a call has no limit on the loss, because the stock has no ceiling. The seller of a put can lose at most the strike minus the premium, when the stock falls to 0.

Real contracts usually cover many units. A standard US stock option covers 100 shares, so a price of 5 means 500 dollars for one contract. This lesson works per share.

## Before expiry

An option is usually worth more than its payoff today, because there's still time for the price to move. The main exception is a European put that's deep in the money. You must wait to be paid the strike, so with interest above 0 it can be worth less.

- **Intrinsic value** is what exercising now would give: `max(S - K, 0)` for a call.
- **Time value** is the rest of the price.

A call is **in the money** if S is above K, **at the money** if they're about equal, and **out of the money** if S is below K. For a put it's the other way round.

| If this rises | Call | Put | Why |
|---|---|---|---|
| Spot | Up | Down | The call buys something that's now worth more |
| Strike | Down | Up | The call owner has to pay more |
| Volatility (how much the price moves) | Up | Up | Bigger gains, but the loss is still limited to the premium |
| Interest rate | Up | Down | The strike is paid later, so it costs less in today's money |

The volatility row is the important one. An option's owner gains from large moves in the right direction, and doesn't suffer from large moves in the wrong one. So uncertainty is worth money.

## Money today and money later

If the riskless interest rate is *r*, then 100 today grows to `100 * exp(r * T)`. In reverse, 100 at time *T* is worth `100 * exp(-r * T)` today. That's **discounting**. At 5% for one year, it's 95.12.

## Put-call parity

Compare two packages, using European options with the same strike and expiry, on a stock that pays no dividends:

- **A**: buy a call, sell a put.
- **B**: buy the stock, and borrow the money that you'll repay with *K* at expiry.

At expiry, if the stock is above *K*, A's call is worth S - K, and the put is worth 0. If it's below, the call is worth 0, and the put costs you K - S. Either way, A is worth **S - K**. B is also worth S - K, as you hold the stock and repay K. Two packages that always end up equal must cost the same today:

```text
C - P = S - K * exp(-r * T)
```

If they didn't, you'd buy the cheap one, sell the dear one, and keep the difference with no risk. That's **arbitrage**. Prices rarely stay out of line for long, because people look for this all the time.

Parity needs no opinion about where the stock is going. It also means that if you can price a call, you can price a put.

## Pricing with one step

Now price an option from scratch. A stock is at 100. Tomorrow it will be either 120 or 90. Interest is 0. What's a call with a strike of 100 worth?

It will pay 20 or 0. Try to copy that with stock and borrowed money. Hold *h* shares:

```text
the stock's outcomes differ by 120 - 90 = 30
the call's outcomes differ by   20 - 0  = 20      so h = 20 / 30 = 2/3

if it's 90:  2/3 of a share is worth 60, and the call is worth 0, so borrow 60
if it's 120: 2/3 of a share is worth 80, repay 60, leaves 20. It matches.

cost today: 2/3 * 100 - 60 = 6.67
```

The call must cost 6.67, or there's an arbitrage. Nobody asked how likely 120 was. If you believe that it's 90% likely, the call still costs 6.67, because the copy does.

There's a shortcut. Find the probability *p* that makes the stock's average equal to today's price: `120p + 90(1 - p) = 100`, so p = 1/3. The call's average under *p* is 20 / 3 = 6.67. This *p* is called the **risk-neutral probability**. It isn't a forecast. It's a tool that gives the price of the copy.

Chain many small steps together, and you have the [binomial tree](/drills/binomial-option). Let the steps become infinitely small, and you get [Black-Scholes](/learn/black-scholes-and-greeks).

## Combining options

| Strategy | Made from | The view behind it |
|---|---|---|
| Call spread | Buy a call, sell one with a higher strike | Up, but not far. Cheaper than a call, with a limited gain |
| Straddle | Buy a call and a put with the same strike | A big move, in either direction |
| Covered call | Own the stock, sell a call | Not much will happen. Collect the premium |
| Protective put | Own the stock, buy a put | Insurance against a fall |

Payoffs add, so draw each one and sum them. The total is made of straight lines, with corners only at the strikes.

## Common mistakes

- **Confusing payoff with profit.** Payoff ignores what you paid.
- **Forgetting that an option can't be worth less than 0** to its owner.
- **Saying that a call is worth more because the stock is expected to rise.** That expectation is already in the stock's price.
- **Using parity with American options or dividends.** The equation above needs neither.

## In an interview

Expect "what's a call?", "draw the profit of a straddle", or "is there an arbitrage in these prices?" For the last, write down parity, put in the numbers, and say which side is cheap. Then remember that you buy at the ask and sell at the bid.

A good sentence: "An option can be priced by copying it with stock and borrowing, so its price depends on the volatility, but not on which way anyone thinks the stock will go."
