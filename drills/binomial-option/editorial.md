The payoffs at expiry are known, so start there and work back. Each earlier value depends on two later ones, and updating from index 0 upwards means that one array is enough.

`p` isn't anyone's forecast. It's the probability that makes the stock grow at the riskless rate on average. The option must be priced that way because a mix of stock and cash can copy it exactly over each step, as the lesson shows for a single one.

The comparison with exercising now is the reason to use a tree. The Black-Scholes formula has no way to express that choice. In this model an American call without dividends is never worth exercising early, so it costs the same as the European one. An American put can be worth more.

The error shrinks roughly in proportion to 1 / `steps`, and the price jumps up and down between odd and even counts. Averaging the two is a common trick.

**Say it aloud:** "It's dynamic programming on a recombining tree: O(n) states per step, O(n squared) in total."
