One machine can't keep up, so we now have forty, in different cities. They **can't talk to each other**, but no ticket may come out twice. They also crash. When one comes back, it has lost everything except its settings.

So we've changed the plan. Machine 0 takes draws 0, 40, 80 and so on, machine 1 takes draws 1, 41, 81, and so on. Each machine knows its draw number. It needs to know **which ticket that is, without knowing about any other draw**.

```cpp
class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed);
    std::uint64_t ticket(std::uint64_t draw) const;
    std::uint64_t draw_of(std::uint64_t ticket) const;  // the other way round, for customer service
};
```

`next` has gone. **There's no room to remember anything**: these are tiny devices, and the machine can't allocate memory. The order still has to look random.
