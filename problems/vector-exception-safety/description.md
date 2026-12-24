## Prerequisites

**What you should already know**

- How `std::vector` grows, and the difference between size and capacity
- Copy and move constructors, and `noexcept`
- How exceptions unwind the stack

**What to study first**

- [Exception safety guarantees](https://en.cppreference.com/w/cpp/language/exceptions#Exception_safety): basic, strong and no-throw
- [`std::move_if_noexcept`](https://en.cppreference.com/w/cpp/utility/move_if_noexcept)
- [`std::allocator`](https://en.cppreference.com/w/cpp/memory/allocator), for getting memory without constructing objects
- [The `<memory>` library](https://en.cppreference.com/w/cpp/memory)
- In Daemon: problem 7, Ring Buffer with Raw Storage

## Task

Implement `Vector<T>`, a growable array like `std::vector`. It must keep its contents intact even when copying a `T` throws in the middle of a reallocation.

```cpp
template <class T>
class Vector {
public:
    Vector() noexcept;
    Vector(const Vector& other);
    Vector(Vector&& other) noexcept;
    Vector& operator=(const Vector& other);
    Vector& operator=(Vector&& other) noexcept;
    ~Vector();

    void push_back(const T& value);
    void push_back(T&& value);
    template <class... Args> T& emplace_back(Args&&... args);  // returns the new element
    void pop_back() noexcept;           // precondition: not empty
    void reserve(std::size_t n);        // never shrinks
    void clear() noexcept;              // keeps the capacity

    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    T* data() noexcept;                 // and a const version
    T& operator[](std::size_t i);       // and a const version, no bounds check
    T* begin() noexcept;                // and end(), plus const versions
};
```

## Requirements

**Storage**

- Unused capacity is raw memory. No `T` object may exist there, so `T` needn't be default-constructible.
- Storage is correctly aligned for `T`, even if `T` is over-aligned (for example `alignas(64)`).
- Growth is amortised O(1): when full, grow the capacity by a factor of at least 1.5. The tests allow at most 40 allocations for 100,000 calls to `push_back`.
- `reserve(n)` makes the capacity at least `n`. It does nothing if the capacity is already enough.

**Exceptions**

- `push_back`, `emplace_back`, `reserve` and copy assignment give the **strong guarantee**: if they throw, the vector's elements, size, capacity and `data()` pointer are exactly as they were, and nothing leaks. The one exception is a `T` that can't be copied and whose move constructor may throw.
- If the copy constructor throws, nothing leaks.
- When growing, move the elements if `T`'s move constructor is `noexcept`, or if `T` can't be copied. Otherwise copy them. Each element is moved or copied once.

**Aliasing and moves**

- The argument may be an element of the same vector, even when the vector is full: `v.push_back(v[0])`, `v.push_back(std::move(v[0]))` and `v.emplace_back(v[0])` must all append the right value.
- Move construction and move assignment take over the other vector's buffer without touching any element, and leave the other vector empty.
- Self-assignment by copy leaves the vector unchanged. Self-assignment by move isn't tested.

## Constraints

- Don't use `std::vector`, `std::string` or another standard container for the storage.
- `T`'s destructor doesn't throw.
- You can ignore sizes so large that the byte count overflows.

## Example

```cpp
Vector<std::string> v;
v.push_back("bid");
v.push_back("ask");
v.push_back(v[0]);   // safe, even if this reallocates
v.size();            // 3
v[2];                // "bid"
```

## Why this matters

"Implement `std::vector`" is a common C++ interview exercise, because one small class covers raw storage, object lifetimes, the rule of five and exception safety. The usual follow-up is why `std::vector` sometimes copies elements when it could have moved them.

It also matters in production. If you forget `noexcept` on a move constructor, every vector of that type copies all its elements each time it grows, and nothing warns you.
