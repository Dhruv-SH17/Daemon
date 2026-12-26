I have a table with some candles on it. When I light one, I know how many seconds it will burn for. Every second I look at the table, and I want to know which candles have just gone out.

```cpp
class Candles {
public:
    bool light(std::uint64_t id, std::int64_t seconds);
    std::vector<std::uint64_t> tick();   // one second passes
    std::size_t burning() const;
};
```

```cpp
Candles table;
table.light(1, 2);
table.light(2, 1);
table.tick();   // {2}
table.tick();   // {1}
```

It's a small table: a few dozen candles at most. I've left a few things out, so ask me before you start.
