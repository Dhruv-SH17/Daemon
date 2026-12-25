## Task

Write the **observer** pattern: a publisher that calls everyone who has subscribed, without knowing who they are. The hard part is what observers do while they're being called.

```cpp
template <class Event>
class Publisher {
public:
    int subscribe(std::function<void(const Event&)> callback);  // returns an id
    void unsubscribe(int id);
    void publish(const Event& event);
    std::size_t size() const;  // how many are subscribed now
};
```

## Requirements

- `publish` calls every subscriber once, in the order they subscribed.
- Ids are never reused. Unsubscribing an unknown id, or the same id twice, does nothing.
- A callback may call `subscribe`, `unsubscribe` and `size` on the same publisher:
  - It may unsubscribe itself, and must be able to finish safely.
  - If it unsubscribes another that hasn't been called yet, that one isn't called.
  - If it subscribes a new one, that one is first called by the next `publish`.
- `size` takes effect at once, even during a publish.
- Callbacks don't call `publish` and don't throw. Everything happens on one thread.

## Example

```cpp
Publisher<int> prices;
int id = 0;
id = prices.subscribe([&](int p) {
    if (p > 100) prices.unsubscribe(id);  // a one-off alert
});
prices.publish(101);
prices.size();  // 0
```
