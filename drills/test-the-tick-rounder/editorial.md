Don't collect examples. Split the inputs into groups that the rule treats differently, then take one from each combination, plus the edges between groups:

| Question | Groups |
|---|---|
| Side | Buy, sell |
| Sign | Negative, zero, positive |
| Position | On a tick, just above, just below |
| Size | Ordinary, beyond 32 bits |

A **table of cases** suits a pure function. Adding one costs a line, and each row says what it's for.

The expected values are written out. Working them out in the test with `price - price % tick` would repeat the bug that the test is meant to find, because `%` gives a negative remainder for a negative price.

**Say it aloud:** "I test one value from each group that the rule treats differently, then the values where one group turns into the next."
