Dynamic programming (DP) means solving each smaller problem once and reusing the answer. The code is short. The skill is deciding what the smaller problems are.

**Recognise it by** "fewest", "most", "cheapest" or "how many ways", with a series of choices where a greedy choice can be wrong.

## Four steps

1. **State.** What must you know about the past to decide the rest? Keep nothing else.
2. **Recurrence.** Write a state's answer in terms of smaller states. Usually you ask: what was the last choice?
3. **Base case.** The smallest states, which need no choice.
4. **Order.** Compute every state after the ones it needs.

The cost is the number of states times the work for each.

## An example

Which is the fewest lots, from the allowed sizes, that add up to a quantity? The state is the quantity. The last lot had some size s, so `best[q] = 1 + min(best[q - s])`, and `best[0] = 0`.

```cpp
int fewest_lots(const std::vector<int>& sizes, int qty) {
    std::vector<int> best(qty + 1, qty + 1);  // qty + 1 means "impossible"
    best[0] = 0;
    for (int q = 1; q <= qty; ++q)
        for (int s : sizes)
            if (s <= q) best[q] = std::min(best[q], best[q - s] + 1);
    return best[qty] > qty ? -1 : best[qty];
}
```

Greedy fails here: for sizes {1, 3, 4} and 6, taking the largest first gives 4 + 1 + 1, but 3 + 3 is better.

The other way to write it is a recursive function that stores its results, called **memoisation**. It's often easier to find first, but deep recursion can overflow the stack.

## Shapes to know

**Take it or skip it.** Each item is used at most once, within a budget (the "knapsack" problem). Go **down** through the budget, so an item can't be used twice:

```cpp
long long best_value(const std::vector<int>& cost, const std::vector<long long>& value, int budget) {
    std::vector<long long> best(budget + 1, 0);
    for (std::size_t i = 0; i < cost.size(); ++i)
        for (int b = budget; b >= cost[i]; --b) best[b] = std::max(best[b], best[b - cost[i]] + value[i]);
    return best[budget];
}
```

**State machine.** Trading questions often have two states, flat and holding. With at most k trades, keep a pair for each trade:

```cpp
long long best_k_trades(const std::vector<int>& prices, int k) {
    std::vector<long long> flat(k + 1, 0), holding(k + 1, LLONG_MIN / 2);
    for (int p : prices)
        for (int t = 1; t <= k; ++t) {
            flat[t] = std::max(flat[t], holding[t] + p);         // sell
            holding[t] = std::max(holding[t], flat[t - 1] - p);  // buy, as trade t
        }
    return flat[k];
}
```

**Two sequences.** `d[i][j]` covers the first i items of one and the first j of the other. Edit distance works like this, and each cell needs only its neighbours above, left and diagonal.

**Best ending here.** For the longest rise, let `len[i]` be the best that ends at item i. That's O(n^2). Keeping the lowest final value for each length, with binary search, makes it O(n log n).

## Common mistakes

- **A state that leaves something out.** If two pasts with the same state can have different futures, the state is wrong.
- **`INT_MAX + 1`.** Use a smaller "impossible" value, or skip those states.
- **Looping upwards over the budget** when each item can be used once.
- **Saving memory too early.** Write the full table first, and reduce it to one row once it works.
- **Returning only the value** when the plan is wanted too. Store each choice and walk back.

## In an interview

Say the state in a full sentence before you write code: "`best[q]` is the fewest lots that add up to exactly q." If you can't say it, you aren't ready to code it. Then give the recurrence and the cost: "There are qty states and I try each size, so it's O(qty x sizes)."
