## Approach

**Columns.** The query needs 12 bytes per trade: price and quantity. In a struct of arrays those bytes are next to each other, so a cache line holds 8 prices or 16 quantities, all useful.

**No branches.** Turn the condition into a number and calculate with it:

```cpp
const std::int64_t keep = std::int64_t{p >= lo} & std::int64_t{p <= hi};  // 1 or 0
const std::int64_t q = qty[i] & -keep;                                    // qty or 0
t.count += keep;
t.volume += q;
t.notional += p * q;
```

`-keep` is either 0 or -1, and -1 has every bit set. So the `&` gives either 0 or the quantity.

## The trap

`p * qty[i] * keep` looks equivalent, but it multiplies the price of a *rejected* trade first. If that price is a sentinel such as `INT64_MAX`, the product overflows, and signed overflow is undefined behaviour. The branch used to protect you from that. When you remove a branch, check that everything it guarded is safe to run every time. The same goes for divisions and pointer reads.

## Measured effect

With 1,000,000 trades at `-O2` on the machine this was written on (Zen 5):

| Version | Random prices | Sorted prices |
|---|---|---|
| Branch, array of structs | 3.3 ns/trade | 1.6 ns/trade |
| Branch, columns | 3.1 ns/trade | 0.4 ns/trade |
| Branchless, columns | 0.7 ns/trade | 0.7 ns/trade |

Two lessons:

- Changing the layout alone barely helps on random data, because wrong guesses take most of the time.
- On sorted data the branch is *faster*. It is almost always guessed right, and rejected trades skip the arithmetic. Branchless code is a trade: you always do all the work, so that you never pay for a wrong guess.

## Is it really branchless?

C++ doesn't promise it either way. A compiler may turn an `if` into a conditional move, or a ternary into a jump. Check the assembly, or measure random against sorted data as the tests do.

## Complexity

O(n) time for both functions. The columns take 12 bytes per trade.

## Follow-up questions

- When would you keep the array of structs? When you mostly use whole records: looking up one order, or sending a trade over the network.
- What would `-O3 -mavx2` change? The loop could handle four prices at a time, because every iteration is now the same. AVX2 has 64-bit compares but no 64-bit multiply, so the notional limits the gain.
- What if only 1% of trades pass? Then the branch is guessed right about 99% of the time, and an `if` is competitive. You could also first collect the matching indices, then process only those.
- What about a hybrid? An array of structs of arrays stores, say, 8 prices, then 8 quantities, and so on. It keeps related fields close together and still suits SIMD.
