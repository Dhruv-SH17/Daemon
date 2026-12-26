Two of our machines send each other messages. Each writes down the time on its own clock when it sends one, and when it receives one. We've put the two logs together, and some messages seem to arrive before they were sent, so the clocks clearly don't agree.

How far apart are they? Tell me as much as the log can prove, and no more.

```cpp
struct Message {
    int from, to;           // machine numbers
    std::int64_t sent;      // read from the sender's clock
    std::int64_t received;  // read from the receiver's clock
};

struct Range {
    std::optional<std::int64_t> lowest, highest;
};

class Clocks {
public:
    Clocks(int machines, const std::vector<Message>& messages);  // two machines, for now
    std::optional<Range> gap(int a, int b) const;                // how far b's clock is ahead of a's
};
```

For example:

```cpp
Clocks clocks(2, {{0, 1, 100, 130}, {1, 0, 200, 190}});
clocks.gap(0, 1);   // 10 to 30
```

I've left a few things open. Ask before you write any code.
