## Task

This table gives each symbol a small integer id. It passes a quick manual test, then crashes in production. The starter has **at least five** memory bugs. Fix them all, by repairing the code or by rewriting what's behind the interface.

```cpp
class SymbolTable {
public:
    int add(const char* name);          // returns the id: 0, then 1, and so on
    const char* name(int id) const;     // nullptr if there's no such id
    int find(const char* name) const;   // -1 if it isn't there
    int size() const;
};
```

## Requirements

- `add` copies the name, so the caller may reuse its buffer. Adding a name that's already there returns its existing id.
- A pointer from `name` stays valid until that table is destroyed or assigned to, however many symbols are added later.
- Copying a table, by construction or assignment, makes an independent one. Assigning a table to itself is safe.
- No leaks, and no access outside a live block.

## Example

```cpp
SymbolTable t;
t.add("AAPL");     // 0
t.add("MSFT");     // 1
t.add("AAPL");     // 0
t.name(1);         // "MSFT"
t.name(2);         // nullptr
```
