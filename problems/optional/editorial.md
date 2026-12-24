## Approach

An anonymous union with a `T` member reserves correctly aligned space without creating a `T`. A `bool` records whether one is there. Every operation then has to keep one rule: the flag is true exactly when the value is alive.

Two small helpers keep that rule in one place. `construct` creates the value and then sets the flag. `reset` clears the flag and destroys the value.

## Assignment

| Left | Right | Action |
|---|---|---|
| has value | has value | Assign with `T`'s `operator=` |
| empty | has value | Construct |
| has value | empty | Destroy |
| empty | empty | Nothing |

Assigning onto an empty `Optional` with `value_ = other.value_` is the classic bug: it calls a member function on an object that doesn't exist. Constructing over an existing value is the opposite mistake, and leaks whatever it owned.

## Exceptions

In `construct`, the flag is set after the constructor returns. If it were set first and the constructor threw, the destructor would later destroy an object that was never created.

`emplace` can't keep the old value, because the new one needs the same bytes. It must therefore end up empty when it throws.

## The conditional destructor

```cpp
~Optional() requires std::is_trivially_destructible_v<T> = default;
~Optional() { reset(); }
```

C++20 allows several destructors with different constraints, and picks the most constrained one that applies. Before C++20, libraries did this by inheriting from one of two storage base classes.

## Complexity

Every operation is O(1), plus the cost of `T`'s own operations. The flag costs `alignof(T)` bytes in most cases, because of padding: `Optional<double>` is 16 bytes.

## Follow-up questions

- **How would you make `Optional<int>` trivially copyable?** Add defaulted copy and move operations with matching `requires` clauses, such as `requires std::is_trivially_copy_constructible_v<T>`. It could then be returned in registers.
- **`std::is_copy_constructible_v<Optional<std::unique_ptr<int>>>` is true here. Is that a problem?** Yes, for generic code that asks before copying. Constrain the copy operations with `requires std::copy_constructible<T>`, as `std::optional` effectively does.
- **Why does a moved-from `Optional` still hold a value?** Emptying it would mean destroying the moved-from value there and then, an extra cost that most callers don't need.
- **Can you avoid the extra flag?** Yes, if `T` has a bit pattern that is never valid, such as a NaN price or a negative quantity. Trading code often uses such a sentinel to keep messages small.
- **Why `std::addressof` and not `&`?** `T` may overload unary `&`.
