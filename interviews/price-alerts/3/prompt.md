The trades now arrive on more than one thread, while client threads add and cancel alerts. **Make the class safe to use from any number of threads.**

Clients also want to be called as soon as an alert fires, so `on_price` takes a function instead of returning a list:

```cpp
void on_price(std::int64_t price, const std::function<void(std::uint64_t id)>& fire);
```

- It calls `fire` once for each alert that this trade sets off, on the calling thread, in the order they were added. It returns once all the calls are done.
- What fires is decided **before the first call**. By then those alerts are no longer waiting: `size` doesn't count them, `cancel` returns `false` for them, and their ids can be used again.
- An alert that's added during a call to `fire` waits for the next trade.
- Every alert ends in one way only. If `cancel` returned `true`, it never fires, and no alert fires twice, whatever the threads do.
- `fire` can do anything the client likes except throw. It may **use the same `PriceAlerts`**, for example to add the alert again, and it may **wait for another thread that is using it**.

`add`, `cancel` and `size` keep their meaning, and the speed you've gained must stay. Remove the old `on_price`.
