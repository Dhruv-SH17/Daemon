## Task

Write a vector clock. Each of `n` nodes keeps a list of `n` counters: how many events it knows about on every node.

```cpp
using Stamp = std::vector<std::uint64_t>;
enum class Order { Before, After, Equal, Concurrent };

class VectorClock {
public:
    VectorClock(std::size_t nodes, std::size_t self);  // all counters start at 0
    Stamp tick();                      // a local event, or sending a message
    Stamp receive(const Stamp& sent);  // a message arrives with the sender's stamp
};

Order compare(const Stamp& a, const Stamp& b);
```

## Requirements

- `tick` adds 1 to this node's own counter and returns the new stamp.
- `receive` first takes the larger value in each position, then adds 1 to its own counter, because a receive is an event too. It returns the new stamp.
- `compare` says how `a` relates to `b`. It's `Before` if every counter in `a` is less than or equal to the one in `b`, and at least one is less. `After` is the reverse. If each is ahead somewhere, they're `Concurrent`.
- All stamps have the same length.

## Example

```cpp
VectorClock a(2, 0), b(2, 1);
Stamp sent = a.tick();         // {1, 0}
Stamp own = b.tick();          // {0, 1}
Stamp got = b.receive(sent);   // {1, 2}
compare(sent, got);            // Before
compare(sent, own);            // Concurrent
```
