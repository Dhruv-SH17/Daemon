## Task

Write `Event`. Coroutines wait for it with `co_await event`, for example until the reference data has loaded. It's all on one thread.

```cpp
class Event {
public:
    Event() = default;
    bool is_set() const noexcept;
    void set();                         // resumes everyone who is waiting
    auto operator co_await() noexcept;
};
```

## Requirements

- `co_await event` pauses the coroutine until `set` is called. If the event is already set, the coroutine carries on without pausing.
- `set` resumes the waiting coroutines before it returns, in the order they started waiting. It marks the event as set first.
- Later calls to `set` do nothing.
- A resumed coroutine may run to its end, which frees its frame, or wait for this event again, which doesn't pause it.
- Neither waiting nor `set` allocates memory.
- An event can't be copied. It outlives everything that waits for it.

## Example

```cpp
Detached strategy(Event& loaded) {
    co_await loaded;
    std::cout << "trading\n";
}
Event loaded;
strategy(loaded);   // prints nothing
loaded.set();       // prints "trading"
```

`Detached` is in the tests. It's a coroutine that starts at once and frees itself when it finishes.
