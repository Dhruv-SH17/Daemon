## Prerequisites

- When to return an error instead of throwing it: [Expected and error handling](/learn/expected-and-error-handling)
- Building and destroying objects by hand: [Object lifetime and RAII](/learn/object-lifetime)
- Useful first: [Implement Optional](/problems/optional), which has the same storage with only one type

## Task

Implement `Expected<T, E>`, which holds either a value of type `T` or an error of type `E`. It's a smaller version of C++23's `std::expected`, in C++20.

```cpp
template <class E> struct Unexpected { E error; };     // given: marks an error

template <class E> class BadExpectedAccess : public std::exception {
public:
    explicit BadExpectedAccess(E e);
    const E& error() const noexcept;
};

template <class T, class E>
class Expected {
public:
    using value_type = T;
    using error_type = E;

    Expected(const T& value);
    Expected(T&& value);
    Expected(Unexpected<E> error);
    // copy and move: construction and assignment. Destructor.

    bool has_value() const noexcept;
    explicit operator bool() const noexcept;

    T& operator*() &;   const T& operator*() const&;   T&& operator*() &&;
    T* operator->();    const T* operator->() const;
    T& value() &;       const T& value() const&;       T&& value() &&;
    E& error() &;       const E& error() const&;       E&& error() &&;

    template <class U> T value_or(U&& other) const&;
    template <class U> T value_or(U&& other) &&;
    template <class F> auto and_then(F&& f) const&;    // and for &&
    template <class F> auto transform(F&& f) const&;   // and for &&
};
```

## Requirements

- Exactly one of the two objects exists at any time, inside the `Expected`. Nothing is allocated, and there's no extra object of either type.
- `value()` throws a `BadExpectedAccess<E>` with a copy of the error if there's no value. On an rvalue, it moves the error into the exception instead. `*`, `->` and `error()` don't check: calling them in the wrong state is the caller's mistake.
- `value_or(x)` returns the value, or `x` converted to `T`.
- `and_then(f)` returns `f(value)`, which is an `Expected<U, E>`. `transform(f)` returns `Expected<U, E>` holding `f(value)`, for whatever type `U` that `f` returns. With an error, neither calls `f`, and both return the error.
- On an rvalue, `*`, `value`, `value_or`, `and_then` and `transform` move the value or the error instead of copying it.
- A moved-from `Expected` still holds the same kind as before, with a moved-from object in it.
- **Assignment.** If the two sides hold different kinds and an exception is thrown, the left side keeps its old value or error. If they hold the same kind, use that type's own assignment, and its guarantee. Assigning an object to itself changes nothing.

## Constraints

- `T` and `E` are object types, not references or `void`, and may be the same type. Neither needs a default constructor.
- Moving an `E` never throws. Copying an `E`, and copying or moving a `T`, may throw.
- If `T` or `E` can't be copied, the copy functions just aren't used. They needn't be removed.

## Example

```cpp
Expected<int, std::string> parse(std::string_view s);

parse("12").transform([](int x) { return x * 2; }).value_or(0);   // 24
parse("x").transform([](int x) { return x * 2; }).value_or(0);    // 0
parse("x").error();                                               // "not a number"
```

## Why this matters

Low-latency code often returns errors instead of throwing them, because a throw costs microseconds. Many firms have a type like this in their own library, from before C++23. It's also a compact test of object lifetime: a union, construction by hand, and an assignment that has to survive an exception halfway through.
