## Task

Write a **min-heap**: a container that always knows its smallest item.

```cpp
template <class T, class Less = std::less<T>>
class MinHeap {
public:
    MinHeap() = default;
    explicit MinHeap(std::vector<T> items);  // O(n)

    void push(T item);     // O(log n)
    const T& top() const;  // O(1)
    T pop();               // O(log n): removes and returns the smallest
    std::size_t size() const;
    bool empty() const;
};
```

## Requirements

- "Smallest" is decided by `Less{}(a, b)`, meaning that `a` comes before `b`. Equal items may come out in any order.
- Building from a vector takes linear time. The tests count comparisons, and allow at most `3 * n`.
- `push` and `pop` make at most `2 * log2(n) + 2` comparisons.
- `T` may be move-only. `top` and `pop` are never called on an empty heap.
- Don't use `std::priority_queue`, sorting, or the standard heap functions.

## Example

```cpp
MinHeap<int> h({5, 1, 4});
h.push(2);
h.pop();  // 1
h.pop();  // 2
h.top();  // 4
```
