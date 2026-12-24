## Prerequisites

**What you should already know**

- How a circular queue works
- The difference between allocating memory and constructing an object in it
- Move-only types, such as `std::unique_ptr`

**What to study first**

- [Object lifetime](https://en.cppreference.com/w/cpp/language/lifetime): when an object starts and stops existing
- [`std::construct_at`](https://en.cppreference.com/w/cpp/memory/construct_at) and [`std::destroy_at`](https://en.cppreference.com/w/cpp/memory/destroy_at)
- [Placement new](https://en.cppreference.com/w/cpp/language/new#Placement_new)
- [`alignas`](https://en.cppreference.com/w/cpp/language/alignas), for raw storage with the right alignment

## Task

Implement a fixed-capacity FIFO queue for use on **one thread**. Items live inside the object, in raw storage, so a slot only contains a `T` while the slot is in use.

```cpp
template <class T, std::size_t Capacity>
class RingBuffer {
public:
    RingBuffer() noexcept;
    ~RingBuffer();
    // not copyable or movable

    template <class... Args>
    bool try_emplace(Args&&... args);  // adds T(args...) as the newest item
    bool push_overwrite(T value);      // adds the newest item, dropping the oldest if full
    std::optional<T> try_pop();        // removes and returns the oldest item
    void clear() noexcept;

    T& operator[](std::size_t i) noexcept;  // 0 is the oldest item
    const T& operator[](std::size_t i) const noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    bool full() const noexcept;
};
```

## Requirements

- `try_emplace` returns `false` when the buffer is full. It then constructs nothing and doesn't touch its arguments.
- If the constructor of `T` throws in `try_emplace`, the exception reaches the caller and the buffer is unchanged.
- `push_overwrite` always stores the value. It returns `true` if it dropped the oldest item to make room, and `false` otherwise.
- `try_pop` returns an empty optional when there is nothing to pop.
- Items are destroyed exactly once, and as soon as they leave the buffer, whether by `try_pop`, `push_overwrite`, `clear` or the destructor.
- No object of type `T` exists in an unused slot. For example, a new buffer has constructed none.
- The buffer never allocates memory.
- All `Capacity` slots are usable.

## Constraints

- `Capacity` is at least 1, and need not be a power of two.
- `T` can be moved without throwing. It may lack a default constructor, be move-only, lack assignment operators, or need more alignment than usual.
- The index passed to `operator[]` is below `size()`.
- Standard containers, smart pointers, `std::variant` and arrays of `std::optional` are not allowed.

## Example

```cpp
RingBuffer<int, 3> r;
r.try_emplace(1);
r.try_emplace(2);
r.try_emplace(3);
r.try_emplace(4);     // false: full
r.push_overwrite(4);  // true: dropped 1
r[0];                 // 2
r.try_pop();          // 2
```

## Why this matters

Trading code keeps the last N of many things: recent trades for a moving average, recent messages for a diagnostic dump, or packets waiting for a gap to be filled. Overwriting the oldest suits data where the newest matters most, and fixed storage means no allocation on the hot path.

The exercise also shows whether you can separate obtaining memory from starting an object's lifetime. `std::vector` relies on the same idea, and so do lock-free queues for types without a default constructor.
