## Task

A basket lists the symbols you need prices for. Find the shortest contiguous stretch of the trade tape that contains all of them.

```cpp
struct Stretch {
    std::size_t first;
    std::size_t length;
    bool operator==(const Stretch&) const = default;
};

Stretch cover(const std::vector<std::string>& tape, const std::vector<std::string>& basket);
```

## Requirements

- The basket can list a symbol more than once. The stretch must then contain at least that many trades in it.
- If several stretches have the shortest length, return the one that starts first.
- Return `{0, 0}` if there's no such stretch.
- The basket has at least one symbol. Both lists have up to 100,000.
- Aim for O(tape + basket) on average.

## Example

```cpp
cover({"A", "B", "X", "A", "C", "B"}, {"A", "B", "C"});  // {3, 3}: A, C, B
cover({"A", "B", "A"}, {"A", "A"});                      // {0, 3}
cover({"A"}, {"B"});                                     // {0, 0}
```
