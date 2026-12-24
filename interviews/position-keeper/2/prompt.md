The numbers were wrong on the first day. After a reconnect, the exchange **sends old fills again**. It can also cancel a fill after the event, which is called a bust, or correct its quantity and price.

```cpp
bool apply(const Fill& fill);
bool bust(std::uint64_t id);
bool correct(std::uint64_t id, std::int64_t quantity, std::int64_t price);
```

- `apply` now returns `true` if the fill was new. If a fill with this id has been applied before, it returns `false` and changes nothing, whatever the other fields say.
- `bust` takes a fill out, as if it had never happened. It returns `false` if the id is unknown or already busted.
- `correct` replaces the quantity (more than 0) and price of a fill, and can be used on it more than once. The symbol and side stay as they were. It returns `false` if the id is unknown or busted.
- A busted fill stays busted. If the exchange sends the original again, it's still a repeat.

`position` and `pnl` stay as they are, and must stay as fast.
