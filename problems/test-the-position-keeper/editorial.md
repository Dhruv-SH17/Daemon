## Approach

Start from the rules, not from examples. A fill can meet a position in five ways: it opens, adds, reduces, closes exactly, or goes through zero. Each happens on two sides. That's ten cases, and then come the odd inputs: a quantity of 0, a price of 0, a negative price, and an average that isn't a whole number.

The solution writes each case as a short **story**: a list of fills, each with the three numbers expected after it. A helper runs them. That has two advantages:

- **Every number is checked after every fill.** Going through zero with the wrong average leaves the position and the profit right, so checking only those would miss it.
- **Stories carry on.** Closing a position and opening another catches state that's left behind.

## Which case catches which bug

| Bug | Caught by |
|---|---|
| A short's profit has the wrong sign | Reducing a short |
| The old average is kept after going through zero | Long to short |
| A sale changes the average | Reducing a long |
| The average isn't cleared when flat | Closing |
| All of a large fill counts as closed | Long to short, realised |
| The last price replaces the average | Adding |
| Profit is overwritten, not added up | Two sales |
| Prices of 0 or below are ignored | Price of zero |
| The average is cut to a whole number | An average between whole numbers |
| A quantity of 0 resets the average | Quantity of zero |

## Choosing the numbers

- **Make different mistakes give different answers.** With quantities of 1, or the same price twice, many bugs cancel out.
- **Work out the expected values by hand.** A copy of the formula in the test repeats its mistakes.
- **Compare doubles with a tolerance.** The two correct versions add up in a different order, so their last digits differ.

## Trade-offs

You could also write a simple reference and compare it with random fills. That finds combinations you didn't think of, but its failures are harder to read, and the reference can share a misunderstanding with the code. For a rule that fits on one page, named cases come first. The [next problem](/problems/test-the-sequence-set) is one where random tests win.

## Follow-up questions

- **How do you know that your tests are good?** Break the code on purpose and see whether they fail. This exercise does that, and mutation testing tools do it automatically.
- **Is there a rule that needs no expected values?** Yes: realised profit plus the open units at the last price equals the cash paid and received plus the position at that price. It holds after any sequence, so it suits a random test.
- **Why return `double` at all?** Because the average can be a fraction. Real systems often keep the total cost as a whole number of ticks, and divide only for display.
