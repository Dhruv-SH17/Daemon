## Task

Orders are sharded by symbol across several servers. With `hash(symbol) % servers`, changing the number of servers moves almost every symbol. Write a consistent hash ring instead.

```cpp
class HashRing {
public:
    explicit HashRing(int points_per_server = 200);
    void add(const std::string& server);
    void remove(const std::string& server);
    const std::string& owner(std::string_view key) const;
};
```

## Requirements

- `owner` always gives the same answer for the same key and set of servers. The order in which servers were added doesn't matter, and nor do servers that have since been removed.
- After `add`, every key either keeps its owner or moves to the **new** server.
- After `remove`, only the keys of that server move.
- With the default 200 points and up to 8 servers, each server owns between half and twice its fair share of a large set of keys.
- Adding a server that's already there, or removing one that isn't, does nothing.
- `owner` throws `std::runtime_error` if there are no servers. It takes O(log(points)) time.
- `std::hash` is good enough. You may assume that no two points have the same hash.

## Example

```cpp
HashRing ring;
ring.add("engine-1");
ring.add("engine-2");
ring.owner("AAPL");       // one of the two, and always the same one
ring.remove("engine-1");
ring.owner("AAPL");       // engine-2
```
