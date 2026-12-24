## Approach

Reduce the problem to sums. With a column for price times size, the volume and the VWAP both come from `groupby(...).sum()`, which runs in compiled code. A function passed to `apply` or `agg` is called once for each group, and with 100,000 groups that takes many seconds.

The same helper summarises both tables. An **outer** join then keeps days that only one of them has.

## The details

- **Date.** Convert to New York time, drop the zone, then `normalize` to midnight. `time.dt.date` would also work, but gives a column of Python objects, which is slow and has the wrong type.
- **Integers.** A missing integer becomes NaN, which turns the whole column into floats. Fill with 0, and convert back.
- **Dividing by 0.** pandas gives infinity for `5 / 0`, not an error. `where` turns the zeros into NaN first.

## Complexity

O(n) for the grouping, plus sorting the groups.

## Follow-up questions

- **Is it fair to compare your VWAP with the market's?** Your own trades are in the market's figure. If you're most of the volume, the two match however badly you traded. Compare with the price when the order arrived as well.
- **Which trades should count towards the market VWAP?** Usually not off-exchange blocks, late reports or auctions you couldn't join. Real data has condition codes for these.
- **How would you update this during the day?** Keep the running money and volume for each symbol. Both only ever add up, which also makes it easy to split across machines.
