## Approach

Start from the grammar, with one rule for each level of precedence:

```
expression := term (('+' | '-') term)*
term       := factor (('*' | '/') factor)*
factor     := '-' factor | '(' expression ')' | number | name | function
```

Each rule becomes a function that reads its part and moves the position on. This is a recursive descent parser. Precedence comes from which function calls which: `expression` asks for whole terms, so every `*` is handled before the `+` around it. The loops make the operators left-associative.

Instead of calculating a value, each function emits steps in **postfix order**: both operands, then the operator. `(bid + ask) / 2` becomes `bid ask + 2 /`. Evaluating is then one pass with a stack: push values, and let each operator replace its operands with the result.

## Details that catch people out

- **Leftover text.** After parsing an expression, check that nothing follows. Otherwise `1 2` and `1)` are accepted.
- **Associativity.** Writing `expression := term '-' expression` turns 10 - 3 - 2 into 9.
- **Unary minus** belongs in `factor`. Treating `-x` as `0 - x` in `expression` breaks `2 * -3`.
- **Lifetime.** Don't keep a `string_view` of the caller's text after the constructor. Copy the names.
- **Copying substrings.** Finding the lowest-precedence operator and splitting the string there is short to write, but it scans and copies the rest at every level, so it's O(n^2) on a long sum.

## Alternatives

The **shunting-yard algorithm** does the same with an explicit stack of operators: before pushing one, pop those that bind at least as tightly. It has no recursion, so nesting depth isn't limited by the call stack. Recursive descent is easier to extend, to explain, and to give good error messages.

## Complexity

O(length) to compile and to evaluate. The stack never holds more values than there are operands.

## Follow-up questions

- How would you make `evaluate` faster? Replace the map lookup: let the caller ask once for each variable's index, then pass an array. Keep the stack between calls, or work out its maximum depth when compiling, so nothing is allocated. After that, fold constants when compiling.
- How do you add comparisons and `&&`? Add a rule for each new precedence level above `expression`. Skipping the right side of `&&` needs a jump step.
- How do you detect overflow? Use `__builtin_add_overflow` and its relatives in `apply`.
- Why not walk a tree? A tree of nodes works, but every step follows a pointer and calls a virtual function. A flat array of steps is contiguous, and usually faster.
