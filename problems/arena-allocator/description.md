## Prerequisites

**What you should already know**

- What alignment is, and why objects need it
- How to use templates and member type aliases
- That standard containers take an allocator as a template argument

**What to study first**

- [Allocator requirements](https://en.cppreference.com/w/cpp/named_req/Allocator), the interface you'll be implementing
- [`std::allocator_traits`](https://en.cppreference.com/w/cpp/memory/allocator_traits), including rebinding and the propagation traits
- [`std::align`](https://en.cppreference.com/w/cpp/memory/align), for how to round an address up
- [Region-based memory management](https://en.wikipedia.org/wiki/Region-based_memory_management), the general idea behind arenas
- In Daemon: problem 6, Bit Toolkit and Price Level Bitmap

## Task

Implement a bump arena, and an allocator that lets the standard containers use it. An arena owns one block of memory. Each allocation just moves an offset forward, and all of it is freed at once.

```cpp
class Arena {
public:
    explicit Arena(std::size_t bytes);     // allocates the block
    ~Arena();
    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    void* allocate(std::size_t bytes, std::size_t align);  // throws std::bad_alloc if it doesn't fit
    void reset() noexcept;                 // makes the whole block available again
    std::size_t used() const noexcept;     // bytes handed out, including padding
    std::size_t capacity() const noexcept;
};

template <class T>
class ArenaAllocator {
public:
    using value_type = T;

    explicit ArenaAllocator(Arena& arena) noexcept;
    template <class U> ArenaAllocator(const ArenaAllocator<U>& other) noexcept;

    T* allocate(std::size_t n);
    void deallocate(T* p, std::size_t n) noexcept;
    Arena* arena() const noexcept;

    // Also needed: operator== between ArenaAllocator<T> and ArenaAllocator<U>, and the propagation traits.
};
```

## Requirements

**Arena**

- The constructor makes one allocation, for the block. Nothing after that allocates.
- The block starts at an address that is a multiple of 16.
- `allocate` returns an address that is a multiple of `align`, which can be any power of two, including values above 16.
- It adds only as much padding as the alignment needs. `allocate(1, 1)` followed by `allocate(8, 8)` leaves `used()` at 16.
- If the request doesn't fit, it throws `std::bad_alloc` and `used()` doesn't change. This must also work for sizes close to `SIZE_MAX`.
- A request for exactly the remaining bytes succeeds. A request for 0 bytes returns a non-null pointer.
- `reset` sets `used()` to 0, and allocation starts again from the beginning of the block. It doesn't run destructors.

**ArenaAllocator**

- It meets the standard allocator requirements, so it works with `std::vector`, `std::list`, `std::map`, `std::unordered_map`, `std::basic_string` and `std::allocate_shared`.
- `allocate(n)` returns memory for `n` objects, aligned for `T`. If `n * sizeof(T)` overflows, it throws `std::bad_alloc` or a class derived from it.
- `deallocate` does nothing.
- Two allocators are equal exactly when they use the same arena, whatever their value types.
- When a container is **move-assigned** or **swapped**, its allocator goes with its contents. When a container is **copy-assigned**, it keeps its own allocator and only the elements are copied.

## Constraints

- One thread uses an arena at a time.
- An arena outlives everything that uses it.

## Example

```cpp
Arena arena(1024);
arena.allocate(1, 1);
arena.allocate(8, 8);            // skips 7 bytes to reach a multiple of 8
arena.used();                    // 16

std::vector<int, ArenaAllocator<int>> v{ArenaAllocator<int>(arena)};
v.push_back(42);                 // the element lives in the arena
```

## Why this matters

Much of the memory in a trading system has an obvious lifetime: parsing one message, or handling one event. An arena makes allocation cost a few instructions, frees everything by setting one number, and keeps objects that are used together next to each other in memory.

The allocator half is where an interview can go deeper. Rebinding, equality and propagation decide whether moving a container is O(1) or O(n), and getting them wrong can be undefined behaviour that a simple test won't show.
