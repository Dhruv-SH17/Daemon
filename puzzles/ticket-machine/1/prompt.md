We need a ticket machine for a prize draw. People press a button and get a ticket. **Every ticket on the roll comes out once, in an order that looks random.**

```cpp
class TicketMachine {
public:
    TicketMachine(std::uint64_t n, std::uint64_t seed);
    std::optional<std::uint64_t> next();
};
```

`n` is the number of tickets on the roll. For example, a machine with `n = 5` might hand out 3, 0, 4, 1, 2.

I haven't said what I mean by "looks random". You may want to ask.
