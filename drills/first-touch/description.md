## Task

On a server with several NUMA nodes, each node has its own memory. By default, Linux places a page on the node of the thread that **first touches** it. Simulate that.

```cpp
class FirstTouch {
public:
    FirstTouch(int nodes, std::size_t pages_per_node);
    bool access(int node, std::uint64_t address);        // true if the access is local
    std::optional<int> home(std::uint64_t address) const;  // the page's node, if it has one
    std::size_t remote_accesses() const;
};
```

## Requirements

- Pages are 4 KiB. A page has no home until it's first accessed.
- The first access places the page on the accessing thread's node. If that node is full, use the next node in order that has room, starting from `node + 1` and wrapping round to 0.
- If every node is full, throw `std::bad_alloc`, and change nothing.
- A page never moves once it's placed.
- `access` returns `true` if the page is on the node that made the access. This includes the first access. Every other access counts as remote.

## Example

```cpp
FirstTouch m(2, 100);
m.access(0, 0x1000);   // true: node 0 touched it first, so it lives there
m.access(1, 0x1008);   // false: the same page, from the other node
m.home(0x1000);        // 0
m.remote_accesses();   // 1
```
