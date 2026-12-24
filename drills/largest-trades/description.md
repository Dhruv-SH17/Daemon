## Task

Keep the `k` largest trade values seen so far, without storing the rest.

```cpp
class LargestTrades {
public:
    explicit LargestTrades(std::size_t k);
    void add(std::int64_t value);
    std::vector<std::int64_t> top() const;  // largest first
};
```

## Requirements

- `top` returns `min(k, trades added)` values. Equal values each count.
- `k` can be 0, and then `top` is always empty.
- `add` is O(log k), and memory is O(k). `top` is O(k log k).

## Example

```cpp
LargestTrades t(2);
t.add(5);
t.add(9);
t.add(7);
t.top();  // {9, 7}
```
