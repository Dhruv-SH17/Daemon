## Task

To suggest a correction for a mistyped symbol, measure how far apart two strings are: the fewest single-character edits that turn `a` into `b`. An edit inserts, deletes or replaces one character.

```cpp
int edit_distance(std::string_view a, std::string_view b);
```

## Requirements

- Either string can be empty. Both have up to 5,000 characters.
- O(a x b) time. Aim for memory proportional to one string, not to the product.

## Example

```cpp
edit_distance("GOGL", "GOOGL");  // 1: insert an O
edit_distance("MSFT", "MFST");   // 2: a swap is two edits
```
