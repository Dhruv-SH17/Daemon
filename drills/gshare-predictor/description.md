## Task

A two-bit counter can't learn a pattern such as taken, not taken, taken, not taken. The *gshare* predictor can: it picks a counter by combining the branch's address with the outcomes of recent branches.

```cpp
class Gshare {
public:
    explicit Gshare(int bits);                   // 1 to 20
    bool predict(std::uint64_t pc) const;
    void update(std::uint64_t pc, bool taken);   // called once per branch, after predict
};
```

## Requirements

- There are `2^bits` two-bit saturating counters. Each starts at 1, and predicts taken when it's 2 or 3.
- The history holds the outcomes of the last `bits` branches, whatever their address. The newest is the lowest bit, with 1 for taken. It starts at 0.
- Both functions use the counter at index `(pc ^ history)`, keeping the lowest `bits` bits.
- `update` moves that counter one step towards `taken`, then adds `taken` to the history.
- `predict` changes nothing.

## Example

```cpp
Gshare g(4);
g.predict(0);        // false: the counter is 1
g.update(0, true);   // counter 0 becomes 2, and the history is now 1
g.predict(1);        // true: 1 ^ 1 is 0, so it uses counter 0
g.predict(0);        // false: counter 1 is still 1
```
