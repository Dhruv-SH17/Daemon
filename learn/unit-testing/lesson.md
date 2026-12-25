A test is worth writing for two reasons: it finds bugs now, and it lets someone change the code later without fear. In trading, that second reason is most of the value, because systems run for years and a mistake costs money within seconds. Interviewers ask "how would you test this?" about almost any code you write.

## What a unit test is

A **unit test** calls a small piece of code with known inputs, and checks what comes out. It needs no network, no files and no other tests, so thousands can run in seconds.

Most have three steps, often called **arrange, act, assert**:

```cpp
TEST(PositionKeeper, SellingPartOfALongKeepsTheAverage) {
    PositionKeeper k;                 // arrange
    k.fill(100, 50);
    k.fill(-40, 53);                  // act
    EXPECT_EQ(k.position(), 60);      // assert
    EXPECT_DOUBLE_EQ(k.average_price(), 50);
}
```

This is GoogleTest, the most common C++ framework. Catch2 and doctest work in much the same way. The name says what should happen, so a failure tells you what broke before you open the file.

## Choosing inputs

You can't try every input, so split them into groups that the rule treats differently, and take one from each. These are **equivalence classes**. If 103 works, 104 probably does too, but -103 might not.

Then test the **edges**, where one group turns into the next. Most mistakes live there, because that's where someone chose between `<` and `<=`. If a session opens at minute 570, test 569 and 570.

Suppose that a function rounds a buy price down to a multiple of the tick, 5:

| Group | Example | Expected |
|---|---|---|
| Between ticks | 103 | 100 |
| On a tick | 100 | 100 |
| Just below a tick | 104 | 100 |
| Zero | 0 | 0 |
| Negative, between ticks | -103 | -105 |
| Beyond 32 bits | 999,999,999,999 | 999,999,999,995 |

The negative row finds a real bug: `price / 5 * 5` gives -100, because C++ integer division rounds towards zero.

A list worth going through for any function:

- **Empty, one, two, many.**
- **The largest and smallest values allowed**, and what a sum or product of them does.
- **Repeated values**, and input that's sorted, reversed or all equal.
- **Calling it twice.** Many bugs are in what the first call left behind.
- **Failure.** What should happen when the input is bad?

## Expected values

Work them out **by hand**, from the rule. If the test calculates `price - price % tick`, it repeats the code's own mistake and passes.

Choose numbers that make different mistakes give different answers. A test with a quantity of 1 and the same price twice passes for many wrong formulas.

Compare doubles with a tolerance. `EXPECT_DOUBLE_EQ` allows 4 units in the last place, and `EXPECT_NEAR` takes the tolerance that you give it.

## The GoogleTest names to know

| Name | What it does |
|---|---|
| `EXPECT_EQ(a, b)` | Records a failure, and carries on |
| `ASSERT_EQ(a, b)` | Records a failure, and returns from the current function |
| `EXPECT_THROW(expr, Type)` | Passes if `expr` throws a `Type` |
| `TEST_F(Fixture, Name)` | Uses a class with shared set-up. Each test gets a new object |
| `TEST_P` | Runs the same test for a list of values |
| `EXPECT_DEATH(expr, "text")` | Runs `expr` in a child process, and expects it to die |

Use `EXPECT` by default, so that one run shows everything that's wrong. Use `ASSERT` when the next line can't work without it, such as before using a pointer.

`ASSERT` returns from the current **function**. Inside a helper, only the helper stops, and the test carries on.

## Coverage, and what it doesn't say

**Line coverage** is the share of lines that ran during the tests. **Branch coverage** asks whether each condition went both ways.

Low coverage proves that something is untested. High coverage proves very little, because a line can run without anything checking its result. Four well-placed checks can run every line of a function and still miss five bugs, as [Close the Coverage Gap](/drills/close-the-coverage-gap) shows.

A better question is: if I broke this line, would a test fail? **Mutation testing** automates that. A tool changes an operator or a constant, runs the tests, and reports each change that nobody noticed. You can do it by hand in a minute. The exercises in this track work in the same way: you write the tests, and they're run against broken versions.

## What makes a good suite

- **Each test has one reason to fail.** A name with "and" in it is often two tests.
- **Tests don't depend on each other**, or on the order they run in.
- **They give the same answer every time.** A **flaky** test fails at random. People learn to run it again, and then ignore a real failure. Fix it or remove it.
- **They check behaviour, not structure.** A test that looks at private members breaks when you tidy the code, though nothing is wrong.

Most suites have many unit tests, fewer **integration tests** that join real parts together, and a handful that run the whole system. The slower a test is, the less often it runs, and the harder its failure is to trace. This shape is called the **test pyramid**.

When you find a bug, write the test that fails **first**, then fix the code. You've then shown that the test can detect it, and that the fix works.

## Common mistakes

- **Testing only the case you had in mind** when you wrote the code.
- **Never seeing the test fail.** A test that can't fail looks exactly like one that passes.
- **Checking too little.** Returning without a crash isn't a result.
- **Chasing a coverage number** with tests that check nothing.
- **Comparing doubles with `==`** after a calculation.

## In an interview

Name groups, not examples: "It depends on the side and the sign, so I'd test each combination, then exactly on a tick and either side of one. Then the largest price, in case something overflows." Do this before you're asked, and use two of the cases to check your own code. If you're asked about coverage, say: "It tells me what I haven't tested. It doesn't tell me that the rest is right."
