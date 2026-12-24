## Task

Return an order in which to start `n` services, so that each starts after everything it depends on.

```cpp
struct Dependency { int before, after; };  // `before` must start first

std::vector<int> start_order(int n, const std::vector<Dependency>& deps);
```

## Requirements

- Services are numbered 0 to n - 1. The result lists each exactly once. Any valid order is accepted.
- Return an empty list if no order exists because of a cycle. A service that depends on itself is a cycle.
- The same dependency can be listed more than once.
- O(n + dependencies), for up to 100,000 services and 300,000 dependencies. Chains can be 100,000 long.

## Example

```cpp
start_order(3, {{2, 0}, {0, 1}});  // {2, 0, 1}
start_order(2, {{0, 1}, {1, 0}});  // {}
```
