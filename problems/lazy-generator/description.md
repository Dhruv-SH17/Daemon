## Prerequisites

- What a coroutine's frame, promise and handle are: [Coroutines](/learn/coroutines)
- Input ranges and sentinels: [Ranges and views](/learn/ranges-and-views)
- Owning a resource, with a move and a destructor: [Move semantics](/learn/move-semantics)

## Task

Write `Generator<T>`, a coroutine that produces values one at a time, as they're asked for. C++23 has `std::generator`. This one is for C++20, so you'll write all of it.

```cpp
template <class T>
class Generator {
public:
    struct promise_type;
    Generator(Generator&& other) noexcept;
    Generator& operator=(Generator&& other) noexcept;
    ~Generator();
    /* an input iterator */ begin();
    std::default_sentinel_t end() const noexcept;
};
```

## Requirements

- **Lazy.** None of the body runs until `begin()`, which runs it to the first `co_yield`. Each `++` runs it to the next one, or to the end.
- **The items are `const T&`.** They refer to the yielded object itself: `co_yield` never copies or moves a value. So `T` may be a type that can't be copied, or has no default constructor. A reference is valid until the next `++`.
- `co_yield` accepts both named objects and temporaries.
- **Exceptions.** If the body throws, the `begin()` or `++` that was running it throws the same exception. After that, the iterator equals the end.
- **Ownership.** The generator owns the coroutine's frame. Destroying it frees the frame, even halfway through.
- It can be moved and move-assigned, but not copied. After a move, iterators from the moved generator stay valid. After an assignment, the old coroutine's frame has been freed by the time both generators are destroyed.
- `Generator<T>` models `std::ranges::input_range`, and can be piped into views such as `std::views::take` as an rvalue.
- The only memory allocated is the coroutine's frame.

## Constraints

- `begin()` is called at most once, as for any single-pass range.
- `T` is an object type, not a reference or `void`.
- `std::generator` and `<generator>` aren't allowed.

## Example

```cpp
Generator<long> ladder(long best, long tick) {
    for (long p = best;; p -= tick) co_yield p;
}
for (long p : ladder(100, 5)) {
    if (p < 90) break;
    std::cout << p << ' ';   // 100 95 90
}
```

## Why this matters

Reading a file of messages, walking a book and merging feeds all have the same shape: a loop that produces, and another that consumes. A generator lets both be written as plain loops, without storing everything in between. Writing one also shows that you know where a coroutine's state lives and who frees it, which is what interviewers ask about.
