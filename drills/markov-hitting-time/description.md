## Task

A Markov chain has states 0 to `n - 1`. From state `s`, it moves to state `t` with probability `p[s][t]` at each step. Find the expected number of steps until it first reaches any target state, from every starting state.

```cpp
std::vector<double> expected_steps(const std::vector<std::vector<double>>& p,
                                   const std::vector<bool>& target);
```

## Requirements

- Element `s` of the result is the answer when starting from `s`. It's 0 if `s` is itself a target.
- Each row of `p` has `n` entries, which add up to 1. A state can move to itself. `n >= 1`.
- You can assume that a target can be reached from every state.
- The row of a target state doesn't matter: the walk ends there.
- Relative error must be below 1e-7, for up to 200 states. Some chains take a million steps on average, so simulating them step by step is too slow.

## Example

Flip a fair coin until two heads in a row. State 0 is "no useful flips", state 1 is "the last flip was heads", and state 2 is the finish.

```cpp
expected_steps({{0.5, 0.5, 0}, {0.5, 0, 0.5}, {0, 0, 1}}, {false, false, true});
// {6, 4, 0}
```
