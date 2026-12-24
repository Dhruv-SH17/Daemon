It was a success, and now every client uses it. There can be **hundreds of thousands of alerts** waiting, most of them far from the current price, and thousands of trades a second. Your scan can't keep up.

Clients also want to change their minds, so add:

```cpp
bool cancel(std::uint64_t id);
```

- `cancel` forgets a waiting alert, and returns `true`. If there isn't one with this id, it returns `false`. A cancelled id can be used again at once.
- Everything else behaves as before, including the order of the ids from `on_price`.
- A trade that sets off nothing must not get slower as alerts pile up, and neither `add` nor `cancel` may look at every alert.

There's still only one thread.
