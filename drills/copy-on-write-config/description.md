## Task

Risk limits are read constantly and changed rarely. Write a holder that works like **RCU** (read, copy, update): an update copies the current version, changes the copy, then publishes it. Readers keep the version they have for as long as they like.

```cpp
template <class T>
class Versioned {
public:
    explicit Versioned(T initial);
    std::shared_ptr<const T> read() const;

    template <class F>
    void update(F change);   // calls change(T&) on a private copy, then publishes it
};
```

## Requirements

- `read` returns the latest published version. That version never changes, and lives until its last reader lets go.
- `read` **never waits for `change` to run**, even if it takes a second. It may take a lock for the time it takes to copy a pointer.
- Updates from several threads are all applied, one after another. None is lost.
- If `change` throws, the exception reaches the caller and the published version stays as it was.
- An old version is freed as soon as nobody holds it.

`T` is copyable. `change` may call `read`, but not `update`.

## Example

```cpp
Versioned<std::map<std::string, int>> limits({{"AAPL", 100}});
auto before = limits.read();
limits.update([](auto& m) { m["AAPL"] = 200; });
before->at("AAPL");          // 100: this reader's version is unchanged
limits.read()->at("AAPL");   // 200
```
