## Task

Write a single-threaded event loop on level-triggered `epoll`.

```cpp
class EventLoop {
public:
    EventLoop();    // throws std::system_error on failure
    ~EventLoop();
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    bool add(int fd, std::function<void()> on_readable);
    bool remove(int fd);
    int run_once(int timeout_ms);
};
```

## Requirements

- `add` watches `fd` for reading. It returns `false` if `fd` is already watched, or if epoll refuses it.
- `remove` stops watching. It returns `false` if `fd` wasn't watched. The caller removes a descriptor before closing it. The loop never closes descriptors that it was given.
- `run_once` waits once with `epoll_wait`, for up to `timeout_ms`, calls the callback of each descriptor that's readable or has hung up, and returns the number of callbacks it ran. If a signal interrupts the wait, it returns 0.
- It must handle at least 64 ready descriptors in one call. The order of callbacks doesn't matter.
- A callback may call `add` and `remove`, for any descriptor **including its own**. It doesn't call `run_once` or throw.
- Once `remove(fd)` returns, that callback is never called again, even if its event had already been collected.
- A callback that is added during `run_once` isn't called before the next `run_once`, even if it reuses the number of a removed descriptor.

## Example

```cpp
EventLoop loop;
loop.add(fd, [&] {
    char buf[256];
    if (read(fd, buf, sizeof buf) == 0) loop.remove(fd);  // end of file
});
while (running) loop.run_once(100);
```
