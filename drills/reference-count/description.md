## Task

Write the counter inside an intrusive smart pointer. The object starts with one owner, and whoever lets go last destroys it.

```cpp
class RefCount {
public:
    void add();         // the caller already owns a reference
    bool release();     // true if this was the last reference
    int  count() const; // for debugging only
};
```

## Requirements

- The count starts at 1.
- However many threads call `release`, exactly one gets `true`: the last.
- The thread that gets `true` sees **everything** the other owners did to the object before they released it. It can then destroy it safely.
- Name the memory order of each atomic operation, and make each one as weak as it can be. Don't use `seq_cst`.

## Example

```cpp
RefCount refs;      // one owner
refs.add();         // two
refs.release();     // false
refs.release();     // true: destroy the object now
```
