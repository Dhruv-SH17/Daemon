## Task

A parser has the symbol as a `std::string_view` into the packet. Looking it up in a `std::unordered_map<std::string, int>` builds a temporary `std::string`, which allocates if the name is long. Write a table that doesn't.

```cpp
class SymbolTable {
public:
    void add(std::string name, int id);                  // replaces any existing id
    std::optional<int> find(std::string_view name) const;
    bool remove(std::string_view name);                  // true if it was there
};
```

## Requirements

- Store the symbols in a `std::unordered_map`, so that lookups take O(1) on average.
- `find` and `remove` never allocate, whatever the length of the name.
- The table owns its names, so the caller's buffer can change after `add`.

## Example

```cpp
SymbolTable t;
t.add("EURUSD", 1);
std::string_view packet = "8=FIX|55=EURUSD|";
t.find(packet.substr(9, 6));   // 1
t.find("GBPUSD");              // empty
```
