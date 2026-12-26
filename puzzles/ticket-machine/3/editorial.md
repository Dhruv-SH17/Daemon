Both machines so far avoid repeats by remembering something: what's left, or what moved. Now nothing can be remembered. So the promise "never twice" has to come from somewhere else.

Think of the finished order as a function: draw number in, ticket out. No repeats means that the function is **one-to-one**. And a calculation is one-to-one if you can always undo it: if two draws gave the same ticket, undoing couldn't tell which one to return.

So the task is to find a calculation that can be undone, and that looks random.

**First idea: `(i * a + b) % n`.** If `a` and `n` have no common factor, it can be undone. But neighbouring draws are always `a` apart. Anyone with two tickets in a row knows all the others.

**What scrambles well?** Multiplying and mixing bits until nothing is recognisable. But a scramble like that is hard to undo, once you cut it down to the size you need. You want to use a scramble without ever having to undo it.

## The Feistel trick

Cut the number in two halves, L and R. In one **round**:

```
new R = L ^ scramble(R, key)
new L = R
```

Can you undo it? You have the new L, which is the old R, untouched. So you can work out `scramble(R, key)` again, and XOR it away to get the old L. That works for **any** scramble, even a terrible one. It never runs backwards.

A small example, with halves of 2 bits. Say L = 01, R = 11, and the scramble of 11 is 11.

```
forward:   L, R = 01, 11   ->   11, 01 ^ 11 = 10
backward:  L, R = 11, 10   ->   old R = 11, old L = 10 ^ 11 = 01
```

One round leaves half of the number as it was, so do several, each with its own key made from the seed. The solution does six. This is a **Feistel network**, after Horst Feistel. The DES cipher was built this way.

## Fitting it to n

Halves of h bits shuffle the numbers from 0 to 2^(2h) - 1, but the roll has `n` tickets. A remainder (`% n`) breaks the promise, because two results can have the same one.

Instead, if a result is `n` or more, **put it through again** until it's on the roll. This is called cycle walking. Why it works:

- A shuffle consists of loops: keep applying it, and you get back to where you started. You started on the roll, so you must meet a number on the roll again.
- Each number on the roll goes to the next one on its loop, skipping those that aren't. Two can't have the same next one, so there are still no repeats.

Going backwards, walk the same loop the other way: undo until you're on the roll.

**Cost.** Four to the power h is less than four times `n`, so it takes fewer than 4 passes on average (for n of 2 or more). The object holds six keys and a few numbers.

**It isn't secure.** It looks random to a person. It hasn't been tested against anyone who tries to break it, and the seed isn't a real key. If guessing a ticket is worth money, use a proven method: format-preserving encryption, such as FF1, with a secret key.

**Say it aloud:** "I don't remember what's gone. I use a function that can be undone, so it can't repeat."

If you'd thought of this in part 2, it would have passed there too, with a counter for the draw number.

**Follow-up: what if we add tickets to the roll later?** Changing `n` changes the whole order, so tickets could repeat. Give the new tickets a roll of their own, with its own seed, and draw it after the first.

**Follow-up: which draw did a customer's ticket come from?** That's `draw_of`, with no log to search. The draw number also tells you which machine it was: the remainder when you divide it by 40.
