We'd like a gauge on the wall that says how busy we are. Something calls you each time an event happens, and now and then someone asks how many there were in the last so many seconds.

```cpp
class EventCounter {
public:
    explicit EventCounter(std::int64_t longest);

    void record(std::int64_t now);
    std::uint64_t count(std::int64_t now, std::int64_t window);
};
```

The caller always passes in the time, so you don't need a clock. `longest` is the longest window that anyone will ask about.

```cpp
EventCounter events(100);
events.record(5);
events.record(12);
events.count(14, 10);   // 2
```

I've left a few things open. Ask me before you write anything.
