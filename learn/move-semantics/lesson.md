Copying a long `std::string` costs an allocation and a copy of the characters. Moving it costs a few words. Many performance bugs are moves that silently became copies.

This builds on [Object lifetime and RAII](/learn/object-lifetime).

## What a move is

A move takes the source's pointer and leaves it with nothing:

```cpp
Buffer(Buffer&& other) noexcept
    : data_(std::exchange(other.data_, nullptr)),   // take it, leave null
      size_(std::exchange(other.size_, 0)) {}
```

The source's destructor will still run, so leave it in a state where that's harmless. A moved-from standard library object is **valid but unspecified**: you can destroy it, assign to it or call `clear()`, but don't rely on its value unless its type promises one.

## `std::move` is a cast

An **lvalue** has a name or address you can use again: `x`, `v[0]`. An **rvalue** is a temporary or something marked as expiring. `T&&` binds to rvalues, and `const T&` to both.

`std::move(x)` only casts `x` to an rvalue. The move happens if an overload taking `T&&` is then chosen. So:

- `std::move` on a `const` object **copies**, because a move constructor can't take a `const` source.
- **A named rvalue reference is an lvalue.** Inside `void set(std::string&& s)`, `name_ = s` copies. Write `name_ = std::move(s)`.

## Rule of zero, rule of five

If every member manages itself, declare no special members. The compiler's are right. This is the **rule of zero**.

If you own a raw resource, write all five: destructor, copy constructor, copy assignment, move constructor and move assignment. For copy assignment, use **copy and swap**: make the copy first, since that may throw, then swap it in, which can't.

The trap is in between. Declaring a destructor or a copy operation stops the compiler from **generating moves**. Even an empty `~Order() {}` does this. The class still compiles, and `std::move` on it copies.

## Why `noexcept` matters

When a `std::vector` grows, it transfers its elements to a new array. If a move threw half way, the old array would already be damaged. So the vector moves only if the move constructor is `noexcept`, and otherwise copies (unless the type can't be copied). One missing word makes every growth a deep copy.

## Returning values

For `return local;`, the compiler usually builds the local directly in the caller's variable. This is the **named return value optimisation**. It's optional, so a copy or move constructor must exist. If it doesn't apply, the local is moved. Writing `return std::move(local);` blocks it and forces a move. For `return Order{};`, C++17 guarantees no copy or move, even for a type that has neither.

## Forwarding references

When `T` is **deduced by that call**, `T&&` accepts anything. For an lvalue `Order`, `T` becomes `Order&`. For an rvalue, it's `Order`. `std::forward<T>` uses that to restore what the caller passed:

```cpp
template <class... Args>
void emplace(Args&&... args) {
    new (slot()) Order(std::forward<Args>(args)...);
}
```

In a class template, `void push(T&& x)` is **not** a forwarding reference, because the class already fixed `T`. It only takes rvalues.

To return exactly what a wrapped function returns, reference included, use `decltype(auto)`. Plain `auto` drops the reference. Similarly, `auto [px, qty] = level;` copies `level`. But if a member is itself a reference, the copy still refers to the original object.

## Common mistakes

- **Forgetting `noexcept`** on a hand-written move.
- **Copying from a named `&&` parameter.**
- **Using `std::move` on a forwarding reference**, which steals from callers who passed an lvalue.
- **Expecting a move to speed up plain data.** Moving 20 integers copies 20 integers.

## In an interview

Expect to write a rule-of-five class and say what `std::move` does. Then come the follow-ups on `noexcept` and self-assignment.

Worth saying: "`std::move` is only a cast. Whether anything moves depends on the overload it selects, and a vector only uses my move constructor if it's `noexcept`."
