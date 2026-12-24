## Task

A router holds many routes, each a subnet and an output port. Several can contain the same address. The one with the **longest prefix** wins, because it's the most specific.

```cpp
class RouteTable {
public:
    void add(std::uint32_t network, int prefix, int port);
    bool remove(std::uint32_t network, int prefix);
    std::optional<int> lookup(std::uint32_t address) const;
};
```

## Requirements

- `prefix` is from 0 to 32, and the bits of `network` after the prefix are zero.
- Adding a route with the same network and prefix as an existing one replaces its port.
- `remove` returns whether the route existed. The other routes are unaffected.
- `lookup` returns `nullopt` if no route contains the address. A `/0` route contains every address.
- The time for a lookup must not grow in proportion to the number of routes. The tests do 200,000 lookups in a table of 50,000 routes.

## Example

```cpp
RouteTable t;
t.add(0x00000000, 0, 1);    // 0.0.0.0/0, the default route
t.add(0x0a000000, 8, 2);    // 10.0.0.0/8
t.add(0x0a010000, 16, 3);   // 10.1.0.0/16
t.lookup(0x0a010203);       // 10.1.2.3: 3
t.lookup(0x0a020203);       // 10.2.2.3: 2
t.lookup(0x08080808);       // 8.8.8.8:  1
```
