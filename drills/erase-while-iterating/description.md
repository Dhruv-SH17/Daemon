## Task

A client disconnects, so all their orders must go. The orders are in a vector in one place, and in a map in another. Write both versions.

```cpp
struct Order { int id; int client; };

std::size_t cancel_client(std::vector<Order>& orders, int client);
std::size_t cancel_client(std::map<int, Order>& orders, int client);   // keyed by id
```

## Requirements

- Remove every order of that client, and return how many there were.
- The other orders keep their relative order.
- The vector version takes linear time. The tests include one with 1,000,000 orders.

## Example

```cpp
std::vector<Order> v{{1, 7}, {2, 7}, {3, 8}, {4, 7}};
cancel_client(v, 7);   // 3, and v is {{3, 8}}
```
