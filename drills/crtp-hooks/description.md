## Task

Write `FeedHandler`, a base class that loops over messages and calls a hook for each. Derived classes supply only the hooks they care about. The calls are resolved at compile time, using the **curiously recurring template pattern** (CRTP).

```cpp
struct Msg { char type; int price; int qty; };   // type is 'T' (trade) or 'Q' (quote)

template <class Derived>
class FeedHandler {
public:
    std::size_t process(std::span<const Msg> messages);

    // Default hooks: do nothing.
    void on_trade(const Msg&) {}
    void on_quote(const Msg&) {}
};
```

## Requirements

- For each message in order, `process` calls the derived class's `on_trade` or `on_quote`. If the derived class doesn't define one, the default runs.
- Hooks run on the original object, so they can change its members.
- Messages of any other type are skipped.
- `process` returns the number of messages that weren't skipped.
- Don't use virtual functions. A handler with no members of its own must be an empty class.

## Example

```cpp
struct Volume : FeedHandler<Volume> {
    int total = 0;
    void on_trade(const Msg& m) { total += m.qty; }
};

Volume v;
v.process(messages);   // v.total is the traded volume
```
