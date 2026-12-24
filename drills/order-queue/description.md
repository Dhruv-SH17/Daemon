## Task

All the orders at one price wait in a queue. Write that queue as an **intrusive** doubly linked list: the links live inside the orders, so the queue allocates nothing.

```cpp
struct Order {
    std::uint64_t id = 0;
    std::uint32_t qty = 0;
    Order* prev = nullptr;
    Order* next = nullptr;
};

class LevelQueue {
public:
    void push_back(Order& o);
    void remove(Order& o);
    void reduce(Order& o, std::uint32_t by);
    Order* front() const;             // nullptr if empty
    std::uint64_t total_qty() const;
    std::size_t size() const;
};
```

## Requirements

- Every function takes O(1) time, however long the queue is.
- `remove` works for an order anywhere in the queue, and sets its `prev` and `next` to `nullptr` so that it can be added again.
- `reduce` lowers an order's quantity. It keeps its place in the queue. `by` is always less than the order's quantity.
- `total_qty` is the sum of the quantities of the orders in the queue.
- `remove` and `reduce` are only given orders that are in this queue. The orders outlive their time in the queue, and the queue doesn't own them.

## Example

```cpp
Order a{1, 50}, b{2, 30}, c{3, 20};
LevelQueue q;
q.push_back(a); q.push_back(b); q.push_back(c);
q.remove(b);
q.reduce(a, 10);
q.front()->id;   // 1
q.total_qty();   // 60
a.next == &c;    // true
```
