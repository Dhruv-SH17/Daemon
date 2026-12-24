Write `UniqueFd`, a class that owns one POSIX file descriptor and closes it when it's destroyed. This is RAII: the object's lifetime controls the resource's lifetime.

```cpp
class UniqueFd {
public:
    UniqueFd() noexcept;                 // owns nothing
    explicit UniqueFd(int fd) noexcept;  // takes ownership of fd
    ~UniqueFd();

    UniqueFd(UniqueFd&& other) noexcept;
    UniqueFd& operator=(UniqueFd&& other) noexcept;
    // not copyable

    int get() const noexcept;                 // the descriptor, or -1
    explicit operator bool() const noexcept;  // true if it owns a descriptor
    int release() noexcept;                   // gives up ownership without closing
    void reset(int fd = -1) noexcept;         // closes the current descriptor, then owns fd
    void swap(UniqueFd& other) noexcept;
};
```

## Requirements

- Every owned descriptor is closed exactly once, with `::close`. `::close` is never called when there is nothing to close.
- Descriptor 0 is valid and must be handled like any other.
- A negative `fd` means "nothing". `get()` then returns -1, whichever negative value was passed in.
- Copying doesn't compile. All the moves are `noexcept`.
- A moved-from object owns nothing.
- Move assignment closes the descriptor that the target held before, and does so before it returns.
- Moving or swapping an object with itself changes nothing and closes nothing.
- `release` returns the descriptor, or -1 if there was none, and leaves the object owning nothing.
- `reset(fd)` does nothing if the object already owns `fd`.
- Don't retry `::close`, even if it fails with `EINTR`.

## Example

```cpp
UniqueFd a(::open("/dev/null", O_RDONLY));
UniqueFd b = std::move(a);  // a.get() == -1, and b owns the descriptor
b.reset();                  // closed here
```

## Why this matters

Feed handlers and order gateways hold sockets, epoll instances, timers and shared memory, and all of these are file descriptors on Linux. A leak on each reconnect eventually exhausts the process's limit. A double close is worse: the kernel reuses descriptor numbers, so the second close may shut a different connection.

Interviewers like this exercise because it's short but covers ownership, the rule of five, `noexcept` and self-assignment. The tests replace `::close` with a version that records each call.
