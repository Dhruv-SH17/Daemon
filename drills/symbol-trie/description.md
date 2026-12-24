## Task

A **trie** is a tree in which each step down is one more letter. Write one that stores ticker symbols.

```cpp
class SymbolTrie {
public:
    bool insert(std::string_view symbol);            // false if already present
    bool contains(std::string_view symbol) const;
    std::size_t count_prefix(std::string_view prefix) const;
    std::string_view longest_match(std::string_view text) const;
};
```

## Requirements

- Every string is made of the letters `A` to `Z`. Inserted symbols have at least one letter, but `prefix` and `text` may be empty.
- `contains` is true only for a whole symbol that was inserted.
- `count_prefix` returns how many stored symbols start with `prefix`. A symbol starts with itself, and everything starts with the empty string.
- `longest_match` returns the longest stored symbol that `text` starts with, or an empty view if there is none. The view may point into `text`.
- Each function takes time proportional to the length of its argument, however many symbols are stored.

## Example

```cpp
SymbolTrie t;
t.insert("GO");
t.insert("GOOG");
t.insert("GOOGL");
t.contains("GOO");         // false: only a prefix
t.count_prefix("GOO");     // 2
t.longest_match("GOOGX");  // "GOOG"
```
