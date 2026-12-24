Traders want to be told when a price gets to a level they care about. Write a class that holds their alerts for one instrument.

```cpp
enum class When { AtOrAbove, AtOrBelow };

class PriceAlerts {
public:
    bool add(std::uint64_t id, When when, std::int64_t price);
    std::vector<std::uint64_t> on_price(std::int64_t price);
    std::size_t size() const;
};
```

- `add` stores an alert. If an alert with this id is waiting, it returns `false` and changes nothing.
- `on_price` is called for each trade. It returns the ids of the alerts that this price sets off, **in the order they were added**.
- An `AtOrAbove` alert is set off by any price that is the same or higher, and an `AtOrBelow` alert by any price that is the same or lower.
- An alert fires **once**. It's then forgotten, so its id can be used again.
- `add` never fires anything itself, even if the last trade was already past the level. The alert waits for the next trade.
- `size` is the number of alerts still waiting.

Prices are in ticks, and can be negative. Expect a few hundred alerts, and one thread.

```cpp
PriceAlerts alerts;
alerts.add(1, When::AtOrAbove, 105);
alerts.add(2, When::AtOrBelow, 95);
alerts.on_price(100);   // {}
alerts.on_price(106);   // {1}
alerts.on_price(106);   // {}
```
