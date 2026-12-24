## Task

Write `ScopeGuard`, which runs a callable when it goes out of scope.

```cpp
template <class F>
class ScopeGuard {
public:
    explicit ScopeGuard(F f);
    ScopeGuard(ScopeGuard&& other) noexcept;
    ~ScopeGuard();                 // runs f(), unless dismissed or moved from
    void dismiss() noexcept;       // cancels the cleanup
};
```

## Requirements

- The callable runs exactly once, when the guard is destroyed. This includes leaving the scope with an exception.
- After `dismiss()`, it never runs.
- Moving hands over the duty: only the new guard can run the callable. If the old guard had been dismissed, so is the new one.
- A guard can't be copied or assigned.
- You can assume that neither calling nor moving `f` throws.

## Example

```cpp
int fd = open_feed();
ScopeGuard close_it([&] { close(fd); });
subscribe(fd);          // if this throws, fd is still closed
close_it.dismiss();     // success: keep it open
```
