Most probability questions are counting questions in disguise. If every outcome is equally likely, the probability of an event is the number of outcomes in it divided by the number of outcomes in total. Count both correctly and you're done, so this lesson is the foundation for the rest of the track.

## Multiply for steps, add for cases

If a choice is made in steps, **multiply** the options at each step. A four-digit PIN has `10 × 10 × 10 × 10 = 10,000` possibilities. If the digits must all differ, each step has one fewer option: `10 × 9 × 8 × 7 = 5,040`.

If there are separate cases that can't happen together, **add** them.

The number of ways to put `n` different things in order is `n!`, read "n factorial": `n × (n - 1) × ... × 1`. So `5! = 120` and `52!` is about `8 × 10^67`.

## Does the order matter?

Pick 3 people from 8 for the roles of chair, secretary and treasurer. The order matters, so there are `8 × 7 × 6 = 336` ways.

Pick 3 people from 8 for a committee with no roles. Each committee was counted `3! = 6` times above, once for each order. So there are `336 / 6 = 56`.

This is the general method: **count with order, then divide by the number of times each result was counted**. The second number is called "8 choose 3":

```
C(n, k) = n! / (k! × (n - k)!)       C(8, 3) = (8 × 7 × 6) / (3 × 2 × 1) = 56
```

`C(n, k) = C(n, n - k)`, because choosing who is in also chooses who is out. That makes `C(52, 50)` easy: it's `C(52, 2) = 1,326`.

The same division handles repeated letters. LEVEL has 5 letters, with two Ls and two Es, so it has `5! / (2! × 2!) = 30` arrangements.

## Count the opposite

"At least one" is a signal to count the complement, which is everything except the event. To find the chance of at least one six in four rolls:

```
P(no six)          = (5/6)^4 = 0.482
P(at least one)    = 1 - 0.482 = 0.518
```

Adding `1/6` four times gives 0.667, which is wrong because it counts rolls with two sixes twice.

The **birthday problem** works the same way. With `n` people and 365 equally likely birthdays, the chance that all differ is `365/365 × 364/365 × 363/365 × ...`. It falls below one half at just 23 people, because 23 people make `C(23, 2) = 253` pairs. A useful estimate for `D` equally likely values is that a collision becomes likelier than not at about `1.18 × sqrt(D)` draws. This is why hash collisions arrive much sooner than people expect.

## Inclusion-exclusion

To count things in A **or** B, add the two and subtract the overlap, which was counted twice:

```
|A or B|      = |A| + |B| - |A and B|
|A or B or C| = |A| + |B| + |C| - |AB| - |AC| - |BC| + |ABC|
```

The signs alternate however many sets there are.

A classic use is letters put into envelopes at random. What's the chance that **none** of the `n` letters is in its own envelope? Let `A_i` be "letter `i` is correct". For any chosen `k` letters, the chance that they're all correct is `(n - k)! / n!`. There are `C(n, k)` ways to choose them, and the product is exactly `1/k!`. So:

```
P(none correct) = 1 - 1/1! + 1/2! - 1/3! + ... ± 1/n!
```

For 4 letters, that's `1 - 1 + 1/2 - 1/6 + 1/24 = 9/24 = 0.375`. It settles very quickly at `1/e`, about 0.368, whether there are 10 letters or 10 million.

## Three pictures worth knowing

**Grid paths.** To walk 4 steps right and 3 up, you make 7 moves and choose which 3 are up: `C(7, 3) = 35` paths. To force a path through a point, multiply the paths to it by the paths from it.

**Stars and bars.** Share 5 identical coins among 3 people. Draw 5 stars and 2 bars, such as `**|*|**`, where the bars separate the people. Every arrangement is one way of sharing, so there are `C(5 + 2, 2) = 21`. In general, `n` identical items among `k` people is `C(n + k - 1, k - 1)`. These arrangements are usually **not** equally likely when items are thrown at random, so use this for counting, not directly for probability.

**Gluing and gaps.** To keep two people together, glue them into one block: 5 people in a row with 2 particular ones adjacent gives `4! × 2 = 48`. To keep people apart, seat the others first and choose gaps between them.

## Symmetry beats arithmetic

Before computing, ask whether everything is interchangeable. Shuffle a deck: what's the chance that the ace of spades is above the ace of hearts? One half, as swapping the two aces turns every "above" shuffle into a "below" one. Roll three dice and get three different numbers. What's the chance that they came out in increasing order? The `3! = 6` orders are equally likely and one is increasing, so it's 1/6.

Code relies on this too. A correct shuffle must make all `n!` orders equally likely, and the first drill shows how a small slip breaks that.

## Common mistakes

- **Treating unequal outcomes as equal.** The sum of two dice has 11 values, but 7 comes up in 6 ways and 2 in only one. Count the 36 ordered pairs instead.
- **Mixing ordered and unordered counts.** Use the same convention for the top and the bottom of the fraction.
- **Adding probabilities that overlap.** Use the complement or inclusion-exclusion.
- **Double counting through "first pick a special one".** Counting hands with at least one ace as `C(4, 1) × C(51, 4)` counts a hand with two aces twice.

## In an interview

Say what an outcome is, and that all outcomes are equally likely, before you count anything. Then test your formula on a tiny case you can list by hand. Interviewers look for the shortcut as well as the answer, so try the complement and symmetry first. A good sentence is: "I'll count ordered pairs, so there are 36 equally likely outcomes, and it's easier to count the ones with no six."
