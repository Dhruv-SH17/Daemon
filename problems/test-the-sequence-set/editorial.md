## Approach

Compare with a **model**: a `std::vector<bool>` with one flag for each number. It's far too slow and large for production, but each function is obviously right. Do the same random operations on both, and compare every answer after every step.

The choice of random numbers decides whether this works:

- **A small domain.** With starts from 0 to 29 and lengths from 1 to 7, ranges overlap, touch and swallow each other constantly. With starts from 0 to 10^15, no two would ever meet, and thousands of rounds would test nothing.
- **Many short runs.** After a dozen additions the set is one solid range, and nothing more can go wrong. 200 fresh starts find more than one long run.
- **Questions between additions.** One version remembers the last "no" and repeats it. You only see that by asking about a number, adding it, and asking about the same number again.

Then add what the model can't reach. It can't hold 10^15 flags, and 38 numbers can't make 100 separate ranges. A 32-bit field and a fixed limit of 64 ranges both survive any number of small random tests, so they get checks of their own.

## Making failures useful

A failed random test that says "false" is worthless. The solution builds a `story` of the operations so far, so a failure reads `add(4, 9) add(2, 3) then contains 3`. You can paste that into a normal test. The seed is fixed, so it also happens again.

## Complexity

200 rounds of 12 additions, with about 80 questions after each, is under 200,000 questions. Even with the sanitizer, that's a fraction of a second.

## Trade-offs

A model can share a misunderstanding with the code, especially if one person wrote both. Properties don't have that problem: here, `count` never goes down, adding the same range twice changes nothing, and the order of additions doesn't matter. They're weaker, though: version 5 passes all three.

## Follow-up questions

- **How is this different from fuzzing?** A fuzzer also makes up inputs, but watches which branches each one reaches and mutates the interesting ones. It's best where the input is raw bytes, such as a parser. You can put this same model comparison inside a fuzz target.
- **Random tests are flaky, aren't they?** Not with a fixed seed. Some teams also run fresh seeds overnight, and print the seed when one fails.
- **What do you do with a failure that has 12 steps?** [Shrink it](/drills/shrink-a-failure), fix the bug, and keep the short version as a regression test.
