`std::from_chars` doesn't throw, allocate or need a terminating zero. It returns the first character it didn't use, and an error code.

- If `end != last`, something wasn't a digit: `"1x"` parses as 1 and stops at the `x`. Forgetting this check is the usual bug.
- When the number is too big, `end` still points after the last digit. So checking `end` first gives the right error for `"99999999999x"`.
- It accepts `-`, but not `+` or spaces.

The caller can't use the result by accident without the word `expected` in front of it, and the reason costs no more than an `enum`.

**Say it aloud:** "Bad input is an ordinary result here, so it belongs in the return type. An exception would cost microseconds each time."
