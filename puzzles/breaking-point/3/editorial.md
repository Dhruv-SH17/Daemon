Look at what a single false result does to plain halving. Say the answer is 700, and the rig wrongly says that 500 broke. You go left. From then on every result is true, and every one says "fine": 250, 375, 437... You end at 500, sure of yourself. The search never looks back, so it never finds out.

**The obvious fix.** Repeat each try until one result has come up more often than the rig can be wrong. With 10 wrong results and 63 steps, that's at least 11 tries at every step, or about 690. It protects every step against 10 wrong results, when the whole run has only 10.

**The next fix.** Search once, check the answer at the end, and start again if it's false. That's good when nothing goes wrong, but one wrong result can waste a whole search. Ten can waste ten.

So a mistake must be **noticed soon** and **cheap to undo**.

## Check what you stand on

At any moment, you believe two things: the lower end is fine, and the upper end breaks. If both are true, you're in the right place, however you got there. So test them. At each step:

1. Try both ends again. If a result disagrees, go back to the range before this one.
2. If both agree, try the middle, and move to that half.
3. If the range is down to one load, there's no middle. Count a confirmation instead. A disagreement takes one away.

Stop when there are `wrong + 1` confirmations.

## Why it's certain

Suppose the final range is false. Then one of its ends is false, so a true result there would disagree. Each confirmation needed a false result. You can't have `wrong + 1` of those.

## What it costs

Measure how many moves you are from the goal, which is the right load with all its confirmations. At the start that's at most `digits + wrong + 1`, where `digits` is the number of binary digits in `max_load`.

- A step with only true results brings you one closer. In a right range, you move to the right half or gain a confirmation. In a wrong one, you go back.
- A step with a false result takes you at most one further away.

At most `wrong` steps have a false result. Each of them costs itself, plus one step to undo it. So there are at most `digits + 3 * wrong + 1` steps, of at most 3 tries. For 2^62 and 10 wrong results, that's 3 x 94 = 282 tries. The limit was 428.

**Other ways that work.** You can check the ends only every few steps, and go back several at once. Or keep a weight for each possible answer, and divide it by some number whenever a result disagrees with it. Then try the load that splits the total weight in half. Neighbouring answers share a weight, so you only store the points where it changes. That needs fewer tries, but it's harder to get right.

**Say it aloud:** "I can't stop it being wrong, so I'll make a wrong result cheap: I check what I believe at each step, and go back one if it fails."

**Follow-up: what if each result is wrong with a chance of 10%, independently of the others, with no limit on the total?** Then you can never be certain, only as sure as you like. The same walk works. It drifts towards the answer, because true results are more common. You'd choose the number of confirmations from the risk that you accept.

**Follow-up: can small answers be quick again, as in the last part?** Yes. Use the same steps on the doubling: check the last load that was fine, then try twice as much. The walk back works in the same way.
