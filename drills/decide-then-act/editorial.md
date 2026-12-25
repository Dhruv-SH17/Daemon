Sort the lines into three kinds: **read**, **decide** and **act**. Gather the reads at the top, put the decision in a function of plain values, and act on what it returns.

The rules can now be tested with a table of numbers and no broker, and `hedge` is so simple that one or two tests with a fake cover it. This is sometimes called a functional core with an imperative shell.

It also fixed a real hazard. The old code read `limit` up to three times. If the limit changed between two reads, it could compare with one value and subtract another.

**Say it aloud:** "I'd pull the decision out into a pure function. It's the part with the bugs, and it's the easiest part to test once nothing else is attached."
