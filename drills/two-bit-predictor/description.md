## Task

Simulate a simple branch predictor: a table of two-bit saturating counters.

```cpp
class TwoBitCounter {                   // starts at 0
public:
    bool predict() const;               // true means "taken"
    void update(bool taken);
};

struct Branch { std::uint64_t pc; bool taken; };   // pc is the address of the branch

std::size_t mispredictions(std::span<const Branch> trace, std::size_t table_size);
```

## Requirements

- The counter holds 0, 1, 2 or 3. It predicts taken for 2 and 3.
- `update` adds 1 if the branch was taken and subtracts 1 if not. It stays at 3 or 0 rather than going past.
- `mispredictions` uses a table of `table_size` counters, which all start at 0. A branch uses entry `pc % table_size`. For each branch, in order, predict first, then update. Return how many predictions were wrong.
- `table_size` is at least 1.

## Example

One branch that is taken four times, not taken once, then taken again:

```cpp
std::vector<Branch> t{{8, true}, {8, true}, {8, true}, {8, true}, {8, false}, {8, true}};
mispredictions(t, 16);  // 3: the first two, and the "not taken"
```
