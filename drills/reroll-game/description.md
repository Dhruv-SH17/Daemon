## Task

A die has one payoff on each face, all equally likely. You make a first roll for free. After each roll, you can stop and take the payoff shown, or pay a fee and roll again, up to a total of `rolls` rolls. You're paid only the **last** roll, less all the fees you paid.

```cpp
double game_value(const std::vector<double>& payoffs, int rolls, double fee);
bool should_reroll(const std::vector<double>& payoffs, double shown, int rolls_left, double fee);
```

- `game_value` returns the expected profit with best play, before the first roll.
- `should_reroll` says whether to pay and roll again when the die shows `shown` and you may roll up to `rolls_left` more times.

## Requirements

- `payoffs` isn't empty, and may be negative, repeated or in any order. `rolls >= 1`, `rolls_left >= 0` and `fee >= 0`.
- `should_reroll` returns `true` if carrying on is worth more than stopping, and `false` if it's worth less, or if no rolls are left. The tests don't use exact ties.
- Results must be within 1e-9. `rolls` can be up to 100,000.

## Example

For a normal die, with payoffs 1 to 6 and no fee:

```cpp
game_value({1,2,3,4,5,6}, 1, 0);        // 3.5
game_value({1,2,3,4,5,6}, 2, 0);        // 4.25
game_value({1,2,3,4,5,6}, 3, 0);        // 4.6667
should_reroll({1,2,3,4,5,6}, 4, 2, 0);  // true: two more rolls are worth 4.25
should_reroll({1,2,3,4,5,6}, 4, 1, 0);  // false: one more roll is worth 3.5
```
