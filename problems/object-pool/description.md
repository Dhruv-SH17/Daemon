## Prerequisites

**What you should already know**

- Constructors, destructors and move semantics
- What `new` does: it allocates memory, then constructs an object
- Singly linked lists

**What to study first**

- [Placement new](https://en.cppreference.com/w/cpp/language/new#Placement_new) and [`std::destroy_at`](https://en.cppreference.com/w/cpp/memory/destroy_at)
- [Free lists](https://en.wikipedia.org/wiki/Free_list), a way to keep track of unused slots
- [Union declarations](https://en.cppreference.com/w/cpp/language/union)
- Why `malloc` can be slow in the worst case, even when it's fast on average
- In Daemon: problem 7, Ring Buffer with Raw Storage

## Task

Implement a pool that holds up to `Capacity` objects of type `T`. All memory is set aside up front, and acquiring or releasing an object takes constant time.

```cpp
template <class T, std::size_t Capacity>
class ObjectPool {
public:
    ObjectPool();
    ~ObjectPool();
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <class... Args>
    T* acquire(Args&&... args);            // constructs a T, or returns nullptr if the pool is exhausted
    void release(T* object) noexcept;      // destroys it and takes the slot back

    std::size_t size() const noexcept;     // objects currently acquired
    static constexpr std::size_t capacity() noexcept;
};
```

## Requirements

- `acquire` constructs a `T` in a free slot, forwarding its arguments to the constructor. If no slot is free it returns `nullptr`, and constructs nothing.
- `release` calls the destructor and makes the slot available again. `release(nullptr)` does nothing.
- Both are O(1), whatever the capacity and however full the pool is.
- The slot released most recently is the next one handed out (last in, first out).
- The pool never allocates after its constructor has finished. The storage may be part of the object, or allocated once in the constructor.
- No `T` exists in a free slot, so `T` needn't be default-constructible. Storage is correctly aligned, even for over-aligned types.
- The free list is **intrusive**: its links live inside the free slots, and there is no bookkeeping per slot elsewhere. The tests check that `sizeof(ObjectPool<T, 1024>)` is at most `1024 * 32 + 64` for a `T` of 32 bytes.
- If `T`'s constructor throws, `acquire` passes the exception on. The slot goes back to the pool, and `size()` is unchanged.
- `T`'s constructor may itself call `acquire` on the same pool, and `T`'s destructor may call `release`.

## Constraints

- `Capacity` is at least 1.
- The pool is used by one thread.
- `release` is only given `nullptr`, or a pointer that came from this pool's `acquire` and hasn't been released yet.
- Every object is released before the pool is destroyed.

## Example

```cpp
struct Order {
    int id;
    double price;
    Order(int i, double p) : id(i), price(p) {}
};

ObjectPool<Order, 2> pool;
Order* a = pool.acquire(1, 99.5);
Order* b = pool.acquire(2, 99.6);
pool.acquire(3, 99.7);              // nullptr: exhausted
pool.release(a);
Order* c = pool.acquire(4, 99.8);   // reuses a's slot, so c == a
```

## Why this matters

`malloc` is usually fast, but its worst case isn't: it may take a lock or ask the kernel for memory. On a hot path that shows up as rare, large latency spikes. An order book adds and removes orders constantly, so trading systems commonly keep them in a pool like this one.

Reusing the latest slot first is deliberate, because its memory is the most likely to still be in the L1 cache. The problem is short, yet it covers placement new, object lifetimes, alignment and exception safety, which makes it a good interview exercise.
