## Prerequisites

**What you should already know**

- Trees, and how to store child links as indices into a vector
- Insertion sort, for keeping a very short list in order

**What to study first**

- [Trie](https://en.wikipedia.org/wiki/Trie): a tree with one character per edge, where each node stands for a prefix
- In Daemon: the lesson on [linked lists and trees](/learn/linked-lists-and-trees)
- The basic version, without ranking (LeetCode 208)

## Task

Build the search box for a trading screen. As the user types a prefix, it suggests the most traded symbols that start with it.

```cpp
class SymbolSearch {
public:
    void trade(std::string_view symbol, std::int64_t volume);  // adds to the symbol's total
    std::vector<std::string> top(std::string_view prefix) const;
};
```

## Requirements

- `top` returns up to three symbols that start with `prefix`, with the highest total volume first. Equal volumes are in alphabetical order.
- A symbol starts with itself. The empty prefix matches every symbol.
- `top` returns an empty list if nothing matches. A symbol exists once it has traded.
- Both functions take time proportional to the length of their text, however many symbols match.

## Constraints

- Symbols are 1 to 12 capital letters, and a prefix is 0 to 12 capital letters.
- Up to 100,000 different symbols, 200,000 trades and 200,000 searches.
- Volumes are from 1 to 10^12, and no total exceeds 10^18.

## Example

```cpp
SymbolSearch s;
s.trade("AAPL", 500);
s.trade("AMZN", 300);
s.trade("AMD", 400);
s.trade("MSFT", 900);
s.top("A");     // {"AAPL", "AMD", "AMZN"}
s.trade("AMZN", 250);
s.top("A");     // {"AMZN", "AAPL", "AMD"}
s.top("AM");    // {"AMZN", "AMD"}
s.top("X");     // {}
```

## Why this matters

The trie is the easy part. The question is really about **precomputing answers where they'll be needed**, and about finding the property that keeps updates cheap. Here, it's that totals only grow. Trading systems do this constantly: the best bid is kept ready, not searched for.
