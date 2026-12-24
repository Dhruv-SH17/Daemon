## Task

You want to know how much memory each part of a system uses. Write an allocator that any standard container accepts, and that keeps count in a `Usage` record.

```cpp
struct Usage {
    std::size_t live_bytes = 0;    // allocated and not yet freed
    std::size_t peak_bytes = 0;    // the highest live_bytes has been
    std::size_t allocations = 0;   // calls to allocate
};

template <class T>
class TrackingAllocator {
public:
    using value_type = T;
    explicit TrackingAllocator(Usage& usage) noexcept;
    template <class U> TrackingAllocator(const TrackingAllocator<U>& other) noexcept;
    T* allocate(std::size_t n);
    void deallocate(T* p, std::size_t n) noexcept;
    Usage* usage() const noexcept;
    // Also needed: operator==
};
```

## Requirements

- Memory comes from `std::allocator<T>`, or directly from `operator new`. If that throws, the record doesn't change.
- `live_bytes` counts bytes, not elements.
- A converted allocator uses the same `Usage` as the original.
- Two allocators are equal exactly when they use the same `Usage`, whatever their value types.
- It works with `std::vector`, `std::map` and `std::list`. The record is right even after moving one container to another with a different `Usage`.

## Example

```cpp
Usage u;
{
    std::vector<int, TrackingAllocator<int>> v(TrackingAllocator<int>{u});
    v.reserve(10);    // u.live_bytes == 40
}                     // u.live_bytes == 0, u.peak_bytes == 40
```
