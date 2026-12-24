## Task

A bet has several possible results. Each has a probability, and a profit per £1 staked: for example, 2 means that you win £2, and -1 means that you lose your stake.

```cpp
struct Outcome {
    double probability;
    double profit;
};

double growth(const std::vector<Outcome>& bet, double f);
double kelly_fraction(const std::vector<Outcome>& bet);
```

- `growth` returns the expected natural logarithm of the factor that your wealth is multiplied by, if you stake a fraction `f` of it, with `0 <= f <= 1`. Return minus infinity if there's any chance of losing everything.
- `kelly_fraction` returns the `f` between 0 and 1 where `growth` is highest.

## Requirements

- Probabilities are positive and add up to 1. Profits are -1 or more, and not all zero.
- You can't borrow, so the answer is never above 1. You can't take the other side, so it's never below 0.
- `growth` must be within 1e-12, and `kelly_fraction` within 1e-6.

## Example

```cpp
kelly_fraction({{0.6, 1}, {0.4, -1}});    // 0.2
growth({{0.6, 1}, {0.4, -1}}, 0.2);       // 0.0201355
kelly_fraction({{0.5, 1}, {0.5, -1}});    // 0, as there's no edge
```
