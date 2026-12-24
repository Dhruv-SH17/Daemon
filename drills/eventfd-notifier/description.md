## Task

An event loop sleeps in `poll` or `epoll_wait`, which only descriptors can wake. Write a descriptor that any thread can use to wake it.

```cpp
class Notifier {
public:
    Notifier();   // throws std::system_error on failure
    ~Notifier();
    Notifier(const Notifier&) = delete;
    Notifier& operator=(const Notifier&) = delete;

    int fd() const;   // the loop watches this for reading
    void notify();    // any thread
    bool consume();   // the loop's thread
};
```

## Requirements

- After `notify`, `fd()` is readable until `consume` is called.
- `consume` returns `true` if there was at least one `notify` since the last `consume`, and makes `fd()` unreadable again. Otherwise it returns `false`. It never blocks.
- Many `notify` calls before one `consume` count as one.
- Use `eventfd`. The descriptor must not be inherited by programs that the process executes.

## Example

```cpp
Notifier n;
n.consume();                // false
n.notify();
n.notify();
// poll(n.fd()) now reports POLLIN
n.consume();                // true
n.consume();                // false
```
