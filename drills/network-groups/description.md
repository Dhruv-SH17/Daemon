## Task

Machines are linked one pair at a time. Track the groups that can reach each other.

```cpp
class Network {
public:
    explicit Network(std::size_t n);              // n separate machines, 0 to n - 1
    bool link(std::size_t a, std::size_t b);      // true if this joined two groups
    bool connected(std::size_t a, std::size_t b);
    std::size_t group_size(std::size_t a);
    std::size_t groups() const;
};
```

## Requirements

- Links work in both directions. A machine is always connected to itself.
- `link` returns `false`, and changes nothing, if the two were already connected.
- `groups` is O(1). The other operations must be close to O(1) amortised, with up to 200,000 machines.

## Example

```cpp
Network net(4);
net.link(0, 1);       // true
net.link(1, 2);       // true
net.link(0, 2);       // false
net.connected(0, 2);  // true
net.group_size(1);    // 3
net.groups();         // 2
```
