Fills now come from several connections, each with its own thread, and reports are drawn from others. **Make every function safe to call from any thread**, and add two more:

```cpp
struct Position {
    std::string symbol;
    std::int64_t position;
    std::int64_t cash;  // what selling brought in, minus what buying cost
};

std::size_t apply_all(std::span<const Fill> fills);
std::vector<Position> snapshot() const;
```

- `apply_all` applies a list of fills that belong together, such as the two legs of a spread. It skips repeats, as `apply` does, and returns how many were new. **No other thread may see some of them applied without the rest.**
- `snapshot` returns every symbol that has had a fill, sorted by symbol, all as of the same moment. A symbol stays in the list if its position has closed, or its fills were busted.
- The same fill may arrive on two connections at once. It still counts once.

Everything else keeps its meaning.
