Each rule guards against a different risk:

- **Skew** is about price risk on what you hold. Selling a little cheaper than you'd like is the cost of getting flat sooner.
- **Rounding away** keeps your edge at least as large as you asked for. Rounding to nearest would give some of it up.
- **Not crossing** keeps you adding liquidity. A crossing quote trades at once and pays the spread instead of earning it. On a real exchange you'd mark the order post-only as well, because the market can move while your order is on its way.
- **The limit** cuts the size on one side only. At the maximum long position you stop bidding, but keep offering, since a sale reduces your risk.

The interviewer may ask for more: a wider spread when volatility is high, faster skew near the limit, or moving `fair` towards the [microprice](/drills/imbalance-and-microprice).

**Say it aloud:** "If I'm long, I lower both quotes. I'm not predicting that the price will fall. I'm paying to reduce my risk."
