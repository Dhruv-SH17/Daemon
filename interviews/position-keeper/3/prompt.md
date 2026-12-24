The risk team wants to look back: "what did we hold in Vodafone at 10:32?" They ask thousands of times, on a day with ten times as many fills as you planned for.

`Fill` gets a new last field:

```cpp
std::int64_t time;      // when it traded, in nanoseconds
```

and `Positions` gets a new function:

```cpp
std::int64_t position_at(std::string_view symbol, std::int64_t time) const;
```

- It's the total of the fills that traded **at or before** `time`. For a symbol that has never traded, it's 0.
- Fills arrive **almost** in order of time, but some are late. A late fill counts from when it traded, not from when it arrived.
- Busts and corrections change the past too: the answer is what we now know to be true. A correction keeps the time of the fill.
- Late fills, busts and corrections are rare, and are nearly always about something recent.
- `position_at` must not read every fill of the symbol.

Everything else stays the same. `position` still counts every fill, whatever its time.
