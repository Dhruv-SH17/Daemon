## Approach

1. **Combine the actions** into one line for each symbol and ex-date: the product of the splits and the sum of the dividends.
2. **Find the close before** each ex-date, with a backward `merge_asof` that doesn't allow an equal date.
3. **Find the first row on or after** it, with a forward one. If there isn't one, the action is in the future, so drop it.
4. **Put each factor on that row**, multiplying if several land on the same one.
5. **Multiply from the end.** A reversed cumulative product for each symbol gives the product of the row's own factor and all later ones. Divide by the row's own, because an ex-date doesn't adjust itself.

Prices use both factors, and volumes only the split.

## Why `1 - d / c`?

Suppose the close was 100, the dividend is 1 and the stock opens at 99. The holder has 99 in stock and 1 in cash, so the return is 0. Scaling the old price by 0.99 gives 99, and the return is 0 there too. The factor is the same as assuming that the dividend bought more shares at once.

Subtracting the dividend instead keeps differences in price right, but not returns. Over decades it can even make old prices negative.

## Mistakes to avoid

- **Using the adjusted close for `c`.** Yesterday's dividend was paid in yesterday's money, so `c` must be raw. In a loop that updates prices in place, it's easy to get this wrong.
- **Applying a factor to the ex-date itself.** The split day then shows a jump, one day late.
- **Applying actions that haven't happened.** Lists of actions include announced ones, and all your prices would be off by a factor of 2.
- **Multiplying the factors of two dividends on one day.** It gives `(1 - a/c)(1 - b/c)`, which isn't quite `1 - (a + b)/c`.

## Complexity

O((n + m) log(n + m)) for the sorts. The loop in the tests is O(n * m).

## Follow-up questions

- **Why does yesterday's adjusted price change over time?** Each new action rescales the whole history. Store raw prices and the actions, and compute adjusted ones when needed. Otherwise, a result from last month can't be reproduced.
- **How do you check the result?** Look for daily moves over 40%, and see if they're near a simple ratio such as 2 or 1/10. A missing split shows up straight away.
- **What about spin-offs and mergers?** A spin-off works like a dividend, with the value of the new shares as the cash. A cash merger ends the series, and the last payment must be counted as a return.
