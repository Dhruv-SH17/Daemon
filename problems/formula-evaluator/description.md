## Prerequisites

**What you should already know**

- Operator precedence, and left associativity: 10 - 3 - 2 is (10 - 3) - 2
- Evaluating postfix with a stack: `3 4 2 * +` is 3 + (4 * 2)

**What to study first**

- [Recursive descent parser](https://en.wikipedia.org/wiki/Recursive_descent_parser)
- In Daemon: the lesson on [stacks and monotonic structures](/learn/stacks-and-monotonic-structures)
- The version with only +, - and parentheses (LeetCode 224)

## Task

Traders write formulas such as `(bid + ask) / 2 - fee`. Compile a formula when it's entered, then evaluate it on every tick.

```cpp
using Variables = std::unordered_map<std::string, std::int64_t>;

class Formula {
public:
    explicit Formula(std::string_view text);  // throws std::invalid_argument if it's malformed
    std::int64_t evaluate(const Variables& vars) const;
};
```

## Requirements

- **Values:** whole numbers such as `42`, and variables. A variable starts with a letter or `_`, followed by letters, digits or `_`.
- **Operators:** `+`, `-`, `*` and `/`, with the usual precedence. All are left-associative. Division discards the remainder, as in C++, so `-7 / 2` is -3.
- **Unary minus** can come before any value, parenthesis, function or other unary minus, and binds more tightly than `*`. So `2 * -3` and `--x` are valid. There's no unary plus.
- **Parentheses**, and two functions with exactly two arguments: `min(a, b)` and `max(a, b)`. `min` and `max` can't be variable names.
- Spaces can appear between any two symbols, but not inside a number or name. `1 2` is malformed.
- The constructor throws `std::invalid_argument` for anything else, including an empty formula and leftover text after a valid one. It checks the whole text, even parts that would never matter.
- `evaluate` throws `std::out_of_range` if a variable is missing, and `std::domain_error` on division by zero. If both apply, either is fine.
- Compiling is O(length), and so is evaluating.

## Constraints

- A formula has up to 300,000 characters. Parentheses, functions and unary minuses are nested up to 1,000 deep.
- Numbers fit in `std::int64_t`, and no calculation overflows it.

## Example

```cpp
Formula f("(bid + ask) / 2 - fee");
f.evaluate({{"bid", 100}, {"ask", 104}, {"fee", 1}});  // 101
Formula("10 - 3 - 2").evaluate({});                    // 5
Formula("max(2, 3) * -4").evaluate({});                // -12
Formula("2 +");                                        // throws std::invalid_argument
```

## Why this matters

Expression evaluation is a classic because it can't be bluffed: precedence, associativity and errors all have to work together. Splitting "compile" from "evaluate" is how real rule engines avoid parsing text on the critical path.
