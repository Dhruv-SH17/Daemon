Work backwards. With one roll, there's no choice, so the value is the plain average. With `n` rolls, you see the first result `x`, and then either take it or play the game with `n - 1` rolls for a fee:

```
V(1) = average of x
V(n) = average of max(x, V(n - 1) - fee)
```

It takes `O(rolls × faces)` time and constant memory. If the faces are sorted and have running totals, each stage needs only a binary search.

The common mistake is to compare each roll with the average of a single roll, 3.5. That ignores the right to roll again after the next one. With three rolls of a normal die, a 4 beats 3.5 but not 4.25, so it should be rerolled.

This is the same method that prices an American option on a tree: at each step, take the larger of exercising now and holding on.

**Say it aloud:** "The value of carrying on is itself a game I've already solved, so I compare what I have with that, not with one more roll."
