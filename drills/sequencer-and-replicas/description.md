## Task

Many exchanges give every input a sequence number, then let several identical machines process the same stream. If each one applies the same inputs in the same order, they all have the same state, and any of them can take over. Write both halves.

```cpp
struct Message { std::uint64_t seq; std::int64_t value; };
struct Gap     { std::uint64_t first, last; };   // both are missing, and everything between

class Sequencer {
public:
    Message publish(std::int64_t value);   // numbered from 1, and kept for replay
    std::vector<Message> replay(std::uint64_t first, std::uint64_t last) const;
};

class Replica {
public:
    std::optional<Gap> receive(const Message& m);
    std::uint64_t applied() const;   // number of messages applied
    std::uint64_t state() const;
};
```

## Requirements

- `replay` returns the messages from `first` to `last`, including both, in order. Leave out any that haven't been published. `first` is at least 1.
- A replica applies messages **strictly in sequence**, each exactly once. Applying a value means `state = state * 31 + value`, starting from 0, in unsigned 64-bit arithmetic. The result depends on the order.
- Messages can arrive early, late or more than once. Keep early ones until they can be applied, and ignore those already applied or already held.
- `receive` returns the **first** gap that remains after dealing with the message, for the caller to request. It returns nothing if no held message is waiting.

## Example

```cpp
Sequencer s;
auto m1 = s.publish(5), m2 = s.publish(7), m3 = s.publish(9);
Replica r;
r.receive(m1);        // nothing: applied 1
r.receive(m3);        // Gap{2, 2}: 3 is held
r.receive(m2);        // nothing: applied 2, then 3
```
