Add up three things: the price received, the hedge's gain over each step, and minus the payoff. The delta must come from the price at the start of a step. Using the price at the end means trading on information you didn't have yet, which is called **look-ahead bias**. It's the most common bug in trading simulations.

The last test runs thousands of random paths. Look at what it reports:

- When the real volatility equals the one used in the price, the average P&L is about 0. Hedging 16 times as often makes the spread of results about 4 times smaller.
- When the real volatility is 30% instead of 20%, the seller loses about 2 on average, however well they hedge. That's roughly the vega, 19.9, times the 0.10 error in volatility.

So hedging removes the risk of which way the stock goes. What's left is a bet on **how much** it moves.

**Say it aloud:** "A delta-hedged short option makes money if the stock moves less than the implied volatility said, and loses if it moves more."
