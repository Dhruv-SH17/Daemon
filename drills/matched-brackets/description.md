## Task

A configuration parser needs to report where the nesting of `()`, `[]` and `{}` goes wrong.

```cpp
std::ptrdiff_t first_error(std::string_view text);
```

## Requirements

- Return the index of the first closing bracket that doesn't match the most recent open one, or that has none to match.
- If the text ends with brackets still open, return `text.size()`.
- Return -1 if everything matches. Ignore all other characters.
- O(n), for up to 1,000,000 characters. The nesting can be just as deep, so don't use recursion.

## Example

```cpp
first_error("{a: [1, 2]}");  // -1
first_error("([)]");         // 2
first_error("(()");          // 3
```
