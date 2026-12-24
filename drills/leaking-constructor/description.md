## Task

A `Session` needs two connections to a gateway: one for orders and one for quotes. The version in the starter code leaks. If the second `connect` throws, the first connection is never closed.

Fix `Session` without changing `Gateway`.

```cpp
class Session {
public:
    explicit Session(Gateway& gateway);   // connects for orders, then for quotes
    ~Session();
    int order_id() const;
    int quote_id() const;
};
```

## Requirements

- The order connection is opened first, then the quote connection.
- If either `connect` throws, the exception is passed on and nothing stays open.
- The destructor closes both, in the reverse order: quotes first, then orders. Each is closed exactly once.
- A `Session` can't be copied.

## Example

```cpp
Gateway g;
{
    Session s(g);        // s.order_id() == 1, s.quote_id() == 2
}                        // closes 2, then 1

g.connects_left = 1;     // the second connect will be refused
Session s(g);            // throws, and g.open is 0
```
