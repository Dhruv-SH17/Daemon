The prize draw went well, so marketing has had an idea. Every customer code that we could ever print goes on one roll. That's about **a million million tickets**. We tried your machine with that number, and it died before the first ticket.

Most of those tickets will never be drawn. We expect to hand out a few thousand.

```cpp
class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed);
    std::optional<std::uint64_t> next();
};
```

Nothing else changes, and the small rolls still have to work. **Make it use memory for what people draw, not for what's on the roll.**
