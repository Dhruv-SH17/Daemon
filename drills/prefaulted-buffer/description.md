## Task

Write a buffer whose memory is ready to use as soon as it's constructed, so that the first write to it on the hot path costs the same as any other.

```cpp
class PrefaultedBuffer {
public:
    explicit PrefaultedBuffer(std::size_t bytes);  // bytes is at least 1
    ~PrefaultedBuffer();
    PrefaultedBuffer(const PrefaultedBuffer&) = delete;
    PrefaultedBuffer& operator=(const PrefaultedBuffer&) = delete;

    std::byte* data();
    std::size_t size() const;  // the number of bytes asked for
};
```

## Requirements

- Get the memory straight from the kernel with `mmap`. `data()` is aligned to a page.
- The buffer starts filled with zeros.
- After construction, writing to any byte causes **no page fault**. The tests count minor faults with `getrusage`.
- The destructor returns the memory to the kernel.
- If the memory can't be mapped, throw `std::bad_alloc`.
- Don't depend on `mlock`: its limit is small for an ordinary user on many systems.

## Example

```cpp
PrefaultedBuffer b(64 << 20);  // slow: 16,384 pages are filled in here
b.data()[5'000'000] = std::byte{1};  // fast: the page is already there
```
