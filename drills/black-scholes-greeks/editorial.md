A `sign` of +1 or -1 turns the call formulas into the put ones, because every `N(d)` becomes `N(-d)` with the opposite sign in front. That's half the code, and half the chances of a typo.

To check your work without a table, bump the input and reprice. The tests do this: `(price(S + h) - price(S - h)) / (2h)` should match delta. In production, exotic options with no closed formula are often handled this way.

Units cause more mistakes than algebra. Screens usually show vega per volatility **point** (divide by 100) and theta per **day** (divide by 365, or by the number of trading days). Ask which is meant.

**Say it aloud:** "A put's delta is the call's delta minus one, and gamma and vega are the same for both. That's just the derivative of put-call parity."
