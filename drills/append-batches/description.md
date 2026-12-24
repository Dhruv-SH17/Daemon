## Task

Market data arrives in small batches. Append each one to a vector of history.

```cpp
struct Tick { long time; double price; };

void append(std::vector<Tick>& history, std::span<const Tick> batch);
```

## Requirements

- Afterwards, `history` holds its old ticks, then the batch, in order.
- Each call makes at most one allocation, and none if the capacity is already enough.
- Growth is amortised O(1) per tick: 10,000 batches of 10 ticks need at most 30 allocations in all.
- `batch` may refer to ticks inside `history` itself. It then means their values before the call.

## Example

```cpp
std::vector<Tick> h{{1, 10.0}, {2, 10.5}};
append(h, h);   // h now has 4 ticks: times 1, 2, 1, 2
```
