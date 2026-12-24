## Prerequisites

- Classes that keep a rule true about their own data: [Object lifetime](/learn/object-lifetime) covers who's responsible for what
- Keeping positions and limits: [Market making and risk](/learn/market-making-and-risk)

## Task

`Blotter` holds the desk's trades for the day. Trades are corrected, moved between books, busted (cancelled afterwards) and reinstated. The blotter also keeps each book's positions and the number of trades that count, so that the screens needn't add them up each time.

Every evening, a job adds up the trades and compares the result with the positions. It has started to find differences:

> - RATES still has a position in a trade that was moved to MACRO.
> - A trader tried to correct a trade to too large a quantity. It was rejected, as it should be, but the position is now missing 100.
> - A correction for 5 lots of an expensive stock was rejected as over the limit. A new trade with the same numbers is accepted.
> - The number of live trades in one book is 18446744073709551615.

The team has fixed two bugs like these before, each by adding a line to one handler. This time, fix the bugs and make the next one less likely.

## Requirements

After every message:

- `position(book, symbol)` is the sum of that book's trades in the symbol that aren't busted. Buys add to `qty` and take `qty * price` from `cash`, and sells do the opposite.
- `live_trades(book)` is the number of the book's trades that aren't busted.
- A message whose reply isn't `ok` has changed nothing.

The rules for messages:

- A busted trade can still be corrected or moved. It doesn't count, but if it's reinstated, it counts with its new details.
- The same limits apply to a correction as to a new trade.
- A change that changes nothing gets `no_change`.

The tests use only `Blotter`, `Trade`, `Position`, `Limits`, `Side` and `Reply`. Keep those as they are. `TradeStore`, `PositionTable` and everything private are yours to change.

## Example

```cpp
Blotter b;
b.on_message("N|1|RATES|ZN|B|100|11025");
b.on_message("N|2|RATES|ZN|S|40|11050");
b.on_message("C|1|90|11025");  // it was 90, not 100
b.position("RATES", "ZN");     // qty 50, cash 40 * 11050 - 90 * 11025
b.on_message("B|2");           // the sale is busted: qty 90
```

## Why this matters

"This code has had three bugs of the same kind. What would you do?" is a good interview question, because the first answer is usually to fix the third bug. A strong answer finds the rule that keeps being broken, and changes the design so that only one place can break it.
