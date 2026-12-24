Two sums for each symbol are enough. Buying 100 at 50 moves the position by +100 and the cash by -5,000. At any moment, P&L is the cash plus the value of the position at the mark.

In the example, the cash is `-5000 + 2120 = -2880`, the position is 60, and `-2880 + 60 * 52 = 240`.

Many candidates start to match sells against buys, first in first out, to work out realised P&L. Nobody asked for it, and it brings in an order that the sums don't need. The sums have a property that's about to matter: **any fill can be taken out again** by applying its opposite.

The transparent hash lets `find` take a `string_view` without building a `std::string`. It's a small thing to mention, not something to spend minutes on.
