Work through a conversion. You own the stock, the right to sell it at `K` (the put), and an obligation to sell it at `K` (the call you sold). Above `K`, the call's owner buys it from you for `K`. Below `K`, you use the put and sell it for `K`. Either way you receive exactly `K`, so the package is a loan that repays `K`. It should cost `K * exp(-r * T)`.

Notice what isn't in the formula: volatility, or any view about where the stock is going. Parity needs no model.

With mid prices, almost every option seems slightly out of line. Once you pay three spreads, the profit nearly always goes. Real apparent breaks usually have a cause: dividends, early exercise or a stock that's expensive to borrow.

**Say it aloud:** "Long call and short put is the same as owning the stock with a loan of the strike. If the prices differ, I buy the cheap one and sell the dear one."
