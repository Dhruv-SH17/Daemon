## Prerequisites

**What you should already know**

- RAII, and how to write a move constructor and move assignment operator
- Basic class templates
- How to use `std::unique_ptr`, including with a custom deleter

**What to study first**

- [`std::unique_ptr`](https://en.cppreference.com/w/cpp/memory/unique_ptr), whose interface you'll be copying in part
- [`noexcept`](https://en.cppreference.com/w/cpp/language/noexcept_spec), and why move operations should have it
- [`[[no_unique_address]]`](https://en.cppreference.com/w/cpp/language/attributes/no_unique_address), for members that take no space
- [Constraints and `requires`](https://en.cppreference.com/w/cpp/language/constraints), for limiting which conversions are allowed
- In Daemon: problem 1, RAII File Descriptor

## Task

Implement `UniquePtr`, a simplified `std::unique_ptr` for single objects. The starter gives you `DefaultDelete`.

```cpp
template <class T, class Deleter = DefaultDelete<T>>
class UniquePtr {
public:
    UniquePtr() noexcept;                        // null
    UniquePtr(std::nullptr_t) noexcept;          // null
    explicit UniquePtr(T* p) noexcept;           // default-constructed deleter
    UniquePtr(T* p, Deleter deleter) noexcept;
    ~UniquePtr();

    UniquePtr(UniquePtr&& other) noexcept;
    UniquePtr& operator=(UniquePtr&& other) noexcept;
    template <class U, class E>
    UniquePtr(UniquePtr<U, E>&& other) noexcept;  // e.g. from a derived class
    // not copyable

    T* get() const noexcept;
    T& operator*() const noexcept;
    T* operator->() const noexcept;
    explicit operator bool() const noexcept;
    Deleter& get_deleter() noexcept;
    const Deleter& get_deleter() const noexcept;

    T* release() noexcept;
    void reset(T* p = nullptr) noexcept;
    void swap(UniquePtr& other) noexcept;
};
```

## Requirements

- Each owned object is passed to the deleter exactly once. The deleter is never called with a null pointer.
- Copying doesn't compile. All the moves are `noexcept`.
- A move transfers the deleter as well as the pointer, and leaves the source null. In a move assignment, the target's old object is deleted by the target's **old** deleter.
- Moving an object to itself changes nothing.
- The converting constructor only takes part in overload resolution when `U*` converts to `T*` and `E` converts to `Deleter`. For example, `std::is_constructible_v<UniquePtr<Derived>, UniquePtr<Base>>` is false.
- `reset(p)` stores `p` **before** it deletes the old object. If the deleter calls `get()` on the pointer being reset, it sees `p`.
- `release` returns the pointer without deleting it, and leaves the object null.
- An empty deleter takes no space: `sizeof(UniquePtr<int>) == sizeof(int*)`. This must also hold for an empty deleter marked `final`, and for a lambda with no captures.

## Constraints

- `T` is not an array type.
- `Deleter` can be default-constructed, copied, moved and assigned without throwing. It may be a function pointer.
- The standard smart pointers are not allowed.

## Example

```cpp
struct Base { virtual ~Base() = default; };
struct Derived : Base {};

UniquePtr<Derived> d(new Derived);
UniquePtr<Base> b = std::move(d);  // d is null
b = nullptr;                       // deletes the Derived
```

The last line needs no extra operator: `nullptr` converts to a temporary `UniquePtr`, which is then moved in.

## Why this matters

Smart pointer questions are a standard way to check that a candidate understands ownership, move semantics and templates. The custom deleter is what makes the type useful in low-latency code. It can return an order to a memory pool instead of the heap, and an empty deleter leaves the result as small as a raw pointer.
