## Task

Loading an `Instrument` is slow, so callers should share one copy. But once nobody is using it, its memory should be freed. Write the cache.

```cpp
struct Instrument { int id; std::string name; };

class InstrumentCache {
public:
    using Loader = std::function<std::shared_ptr<const Instrument>(int id)>;

    explicit InstrumentCache(Loader loader);
    std::shared_ptr<const Instrument> get(int id);
    std::size_t purge();   // forgets dead entries, and returns how many there were
};
```

## Requirements

- While any caller still holds the instrument, `get(id)` returns that same object and doesn't call the loader.
- Otherwise `get(id)` calls the loader once, remembers the result and returns it.
- The cache itself never keeps an instrument alive.
- `purge()` removes the entries whose instrument has been destroyed.
- Any thread may call any function at any time. It's fine to hold a lock while loading.
- The loader never returns null, never throws and never calls the cache.

## Example

```cpp
auto a = cache.get(7);   // loads 7
auto b = cache.get(7);   // a == b, no load
a.reset();
b.reset();               // the instrument is destroyed here
cache.get(7);            // loads 7 again
```
