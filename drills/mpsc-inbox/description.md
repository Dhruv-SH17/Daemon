## Task

Write an unbounded, lock-free inbox. Many threads post messages, and **one** consumer collects everything that has arrived.

```cpp
template <class T>
class Inbox {
public:
    ~Inbox();
    void post(T value);        // any thread
    std::vector<T> drain();    // consumer thread only
};
```

## Requirements

- `drain` returns every message that has arrived and leaves the inbox empty. If there are none, it returns an empty vector. It never waits.
- Messages from one producer come out in the order that it posted them. In a single-threaded program, all messages come out in the order they were posted.
- Each message is returned exactly once.
- `T` is movable, and may be move-only.
- Nothing leaks, including messages that were never drained.
- No locks. Name the memory orders and don't use `seq_cst`.

`post` may allocate. No thread is using the inbox when it's destroyed. Copying isn't needed, so disable it.

## Example

```cpp
Inbox<std::string> in;
in.post("new");
in.post("cancel");
in.drain();   // {"new", "cancel"}
in.drain();   // {}
```
