## Prerequisites

**What you should already know**

- How to use `std::optional`
- The five special member functions
- Constructing and destroying objects in raw storage

**What to study first**

- [Union declarations](https://en.cppreference.com/w/cpp/language/union) whose members have constructors
- [Trivial destructors](https://en.cppreference.com/w/cpp/language/destructor#Trivial_destructor), and why it's useful to keep them
- [Constraints on member functions](https://en.cppreference.com/w/cpp/language/constraints), which C++20 allows on destructors too
- In Daemon: problem 7, Ring Buffer with Raw Storage

## Task

Implement `Optional<T>`, which either holds a `T` or is empty. The value lives inside the object, in storage whose lifetime you control.

```cpp
template <class T>
class Optional {
public:
    Optional() noexcept;                      // empty
    Optional(const T& value);
    Optional(T&& value);
    Optional(const Optional& other);
    Optional(Optional&& other) noexcept(/* see below */);
    Optional& operator=(const Optional& other);
    Optional& operator=(Optional&& other) noexcept(/* see below */);
    ~Optional();

    template <class... Args> T& emplace(Args&&... args);
    void reset() noexcept;

    bool has_value() const noexcept;
    explicit operator bool() const noexcept;

    T& operator*() &;                         // precondition: not empty
    const T& operator*() const&;
    T&& operator*() &&;
    T* operator->();                          // precondition: not empty
    const T* operator->() const;

    T& value() &;                             // throws std::bad_optional_access if empty
    const T& value() const&;

    template <class U> T value_or(U&& fallback) const&;
    template <class U> T value_or(U&& fallback) &&;
};
```

There is no `nullopt` here: use the default constructor or `reset()`.

## Requirements

**Lifetimes**

- An empty `Optional` contains no `T`. So `T` needn't be default-constructible, and creating an empty one constructs nothing.
- Nothing is allocated, and `sizeof(Optional<T>)` is at most `sizeof(T) + alignof(T)`.
- Every `T` that is constructed is destroyed exactly once.
- `Optional<T>` is trivially destructible exactly when `T` is.

**Copying and assigning**

- If both sides hold a value, assignment uses `T`'s own assignment operator. If only the right side does, it constructs a new `T`. If the right side is empty, the left becomes empty.
- Moving from an `Optional` that holds a value leaves it holding a moved-from value, as `std::optional` does. It doesn't become empty.
- Self-assignment by copy leaves the object unchanged.
- The move constructor is `noexcept` exactly when `T`'s is. Move assignment is `noexcept` exactly when both `T`'s move constructor and its move assignment are.
- `Optional<T>` works with move-only types, as long as nothing copies it.

**Exceptions**

- If `T`'s constructor throws during construction or assignment into an empty `Optional`, the exception is passed on and the `Optional` is still empty.
- `emplace` destroys any old value first, then constructs the new one from `args`. If that throws, the `Optional` is empty.

**Access**

- `value_or` returns the value if there is one, and otherwise `fallback` converted to `T`. Called on an rvalue, it moves the value out.

## Constraints

- `T` is a non-const object type, not an array or a reference, and its destructor doesn't throw.
- The arguments of `emplace` don't refer to the current value.
- `constexpr` support isn't required.
- Don't use `std::optional`, `std::variant` or a smart pointer.

## Example

```cpp
Optional<std::string> name;
name.has_value();             // false
name.value_or("unknown");     // "unknown"
name.emplace(3, 'x');         // "xxx"
name->size();                 // 3
name.reset();
name.value();                 // throws std::bad_optional_access
```

## Why this matters

`Optional` is a compact test of manual lifetime management: when to construct, when to assign, and what state you're in if a constructor throws.

The trivial destructor has a real cost attached. A type with a non-trivial destructor or copy operation can't be passed or returned in registers under the usual x86-64 Linux calling convention, so it goes through memory. Choosing members with `requires`, as you do here, is how C++20 library code avoids that overhead for simple types such as prices and quantities.
