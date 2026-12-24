A fold expression applies an operator across a pack:

| Written | Means |
|---|---|
| `(xs + ... + 0)` | `x1 + (x2 + (x3 + 0))` |
| `((x == cs) \|\| ...)` | `(x == c1) \|\| ((x == c2) \|\| ...)`, stopping at the first `true` |
| `(f(xs), ...)` | `f(x1), f(x2), f(x3)`, in that order |

An empty pack is only allowed for `&&` (true), `||` (false) and the comma, or when you supply a starting value.

The comma fold is the everyday one. It has a guaranteed left-to-right order, unlike the arguments of a function call.

**Say it aloud:** "The fold is expanded at compile time, so there's no loop or recursion left at run time."
