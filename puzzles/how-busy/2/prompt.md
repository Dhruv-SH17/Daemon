The gauge worked, so now everything has one, down to the network cards. They see far more events than we could ever store, and each counter has to live in a small fixed block of memory: **eight kilobytes, and nothing on the heap**.

I know that you can't be exact any more. Nobody reads the last digit on a gauge, so you can be **up to 10% out**. But I do want to be able to rely on that figure.

```cpp
class EventCounter {
public:
    explicit EventCounter(std::int64_t longest);

    void record(std::int64_t now);
    std::uint64_t count(std::int64_t now, std::int64_t window);
};
```

The interface hasn't changed. People still ask about any window they like, long or short. Before you settle on a design, ask what the traffic can look like.
