Trading interviews often include arithmetic without a calculator, and system design interviews always include estimates. Speed comes from a small set of methods and memorised numbers, plus practice. This lesson gives you the methods. Do the checks against a clock, in your head.

## Multiplying

**Break it up.** Work from the big part down, keeping a running total: `37 × 24 = 37 × 20 + 37 × 4 = 740 + 148 = 888`.

**Round and correct.** `49 × 36 = 50 × 36 - 36 = 1,764`.

**Difference of squares.** If two numbers sit the same distance either side of a round one, `(a - b)(a + b) = a² - b²`. So `38 × 42 = 40² - 2² = 1,596`.

**Halve and double.** `35 × 16 = 70 × 8 = 560`.

**Squares ending in 5.** Multiply the tens digit by the next number up and put 25 on the end: `45²` is `4 × 5 = 20`, so 2,025.

**Near 100.** `96 × 93`: they're 4 and 7 short. Take both off 100 to get 89, then multiply the shortfalls to get 28: `8,928`.

## Dividing and percentages

Know these fractions by heart, because they turn division into multiplication:

| Fraction | Decimal | Fraction | Decimal |
|---|---|---|---|
| 1/6 | 0.1667 | 1/9 | 0.1111 |
| 1/7 | 0.1429 | 1/11 | 0.0909 |
| 1/8 | 0.125 | 1/12 | 0.0833 |
| 1/16 | 0.0625 | 1/32 | 0.03125 |

To divide by 5, double and divide by 10. To divide by 25, multiply by 4 and divide by 100.

Percentages swap: 8% of 25 is 25% of 8, which is 2. Build awkward ones from easy ones: 17.5% is `10% + 5% + 2.5%`, each half of the one before.

To compare two fractions, cross-multiply. Is `5/8` more than `7/11`? `5 × 11 = 55` and `7 × 8 = 56`, so no, just less.

## Roots, powers and logs

**Square roots.** Start from the nearest square and correct by the difference over twice the root:

```
sqrt(a² + d) ≈ a + d / (2a)         sqrt(105) ≈ 10 + 5/20 = 10.25   (exactly 10.247)
```

**Small changes.** For small `x`, `(1 + x)^n ≈ e^(nx)`, which is about `1 + nx + (nx)²/2`. So 1% growth for 20 periods is about `e^0.2 ≈ 1.22`.

**Rare events.** `(1 - 1/n)^n ≈ 1/e = 0.37`. If something has a 1 in 1,000 chance per try, the chance that it never happens in 1,000 tries is 37%.

**Doubling.** Growth of `r`% doubles in about `70/r` periods. People often use 72, because it divides nicely.

**Powers of two.** `2^10 ≈ 1,000`, `2^20 ≈ a million`, `2^30 ≈ a billion`. Then `2^24 = 16 × 2^20`, about 16.8 million. Going back, 10 billion needs about `log2(10) + 30 = 33.3`, so 34 bits.

Useful constants: `ln 2 = 0.69`, `ln 10 = 2.30`, `e = 2.718`, `sqrt(2) = 1.414`, `sqrt(3) = 1.732`, `log2(10) = 3.32`.

## Estimating a system

Turn everything into powers of ten, round hard, and keep the units.

- A day has 86,400 seconds, so about `10^5`. A 6.5-hour trading day has 23,400.
- At 5 GHz, a cycle is 0.2 ns. A miss to main memory is roughly 100 ns, or 500 cycles. That's approximate, and varies between machines.
- Light in fibre covers about 200 km per millisecond, or 5 ns per metre.
- 1 Gbit/s is 125 megabytes per second. One byte takes 8 ns.

*Example.* A feed sends 1 million messages a second at peak, with 40 bytes in each. That's 40 MB/s, or 320 Mbit/s, which is a third of a 1 Gbit/s link before headers. If each message must be handled before the next arrives, you have 1 µs, about 5,000 cycles at 5 GHz.

## Estimating the unknown

How many piano tuners are there in London? Split the question into factors that you can guess within a factor of two, and say each aloud. Errors in different factors partly cancel. When you're unsure, pick a low and a high figure that you'd be surprised to miss, and take their **geometric** mean: between 100 and 10,000 it's `sqrt(100 × 10,000) = 1,000`, not 5,050.

An option estimate worth knowing: a call or put with the strike at the current price `S` is worth about `0.4 × S × volatility × sqrt(time in years)`, if interest rates are near zero. [Black-Scholes and the Greeks](/learn/black-scholes-and-greeks) explains why.

## Checking

- **Last digit.** `37 × 24` must end in 8, because `7 × 4 = 28`.
- **Size.** Round both numbers first, `40 × 25 = 1,000`, so 888 is plausible and 8,880 isn't.
- **Nines.** Add up the digits until one is left. `37` gives 1 and `24` gives 6, so the product should give 6. `888` gives 24, then 6.

## Common mistakes

- **Mixing up bits and bytes.** Networks are quoted in bits, and files in bytes.
- **Carrying too much precision.** An estimate of 2,341.7 GB isn't better than "about 2.3 TB".
- **Going silent.** The interviewer can't give credit for steps they don't hear.
- **Practising only when fresh.** Do ten minutes a day under time pressure. It's the kind of skill that fades.

## In an interview

If a test is timed, find out whether wrong answers lose marks, and skip anything slow. When you're asked to estimate, state the plan before the numbers: "I'll take messages per second, times bytes, times seconds in the day." Round openly, "23,400 seconds, call it 25,000", and say at the end which way your rounding pushed the answer.
