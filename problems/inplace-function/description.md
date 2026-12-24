## Prerequisites

**What you should already know**

- What `std::function` does, and that it may allocate
- Lambdas with captures, and what the compiler turns them into
- Placement new, and constructing objects in raw storage

**What to study first**

- [Type erasure](https://en.wikipedia.org/wiki/Type_erasure)
- [Function pointers](https://en.cppreference.com/w/cpp/language/pointer#Pointers_to_functions), and how a vtable is built from them
- [`std::move_only_function`](https://en.cppreference.com/w/cpp/utility/functional/move_only_function), the C++23 type closest to this one
- [Constraints and `requires`](https://en.cppreference.com/w/cpp/language/constraints)
- In Daemon: problems 7, Ring Buffer with Raw Storage, then 27, Implement Optional

## Task

Implement `InplaceFunction`, a wrapper that holds any callable with a given signature, like `std::function`. It never allocates: the callable lives in a fixed buffer inside the object, and one that doesn't fit is rejected at compile time.

```cpp
template <class Signature, std::size_t Capacity = 48>
class InplaceFunction;                       // only R(Args...) is defined

template <class R, class... Args, std::size_t Capacity>
class InplaceFunction<R(Args...), Capacity> {
public:
    InplaceFunction() noexcept;              // empty
    template <class F> InplaceFunction(F&& f);   // constrained, see below
    InplaceFunction(InplaceFunction&& other) noexcept;
    InplaceFunction& operator=(InplaceFunction&& other) noexcept;
    InplaceFunction(const InplaceFunction&) = delete;
    InplaceFunction& operator=(const InplaceFunction&) = delete;
    ~InplaceFunction();

    R operator()(Args... args);              // throws std::bad_function_call if empty
    explicit operator bool() const noexcept; // true if it holds a callable
    void reset() noexcept;                   // destroys the callable
};
```

## Requirements

**Compile-time checks**

Let `D` be `std::decay_t<F>`. The converting constructor takes part in overload resolution only if all of these hold, so that `std::is_constructible_v<InplaceFunction<Sig, N>, F>` gives the right answer:

- `D` isn't this same `InplaceFunction` type.
- `sizeof(D) <= Capacity`, and `alignof(D) <= alignof(std::max_align_t)`. A callable of exactly `Capacity` bytes fits.
- `D` can be constructed from `F`, and its move constructor is `noexcept`.
- `D` can be called as an lvalue with `Args...`, and the result converts to `R`. If `R` is `void`, any result is accepted and discarded.

**Behaviour**

- The constructor stores a `D` built from `std::forward<F>(f)`. Move-only captures work.
- Calls go to the stored object itself, so a `mutable` lambda keeps its state between calls.
- Anything `std::invoke` accepts works, including pointers to member functions.
- Arguments are forwarded: a move-only argument can be passed by value, and a reference parameter refers to the caller's object. Exceptions from the callable reach the caller.
- Moving transfers the callable and leaves the source empty. Assignment destroys the old callable. Self-move-assignment changes nothing.
- Every stored callable is destroyed exactly once.

**Layout**

- Nothing ever allocates.
- `sizeof(InplaceFunction<Sig, N>)` is at most `N + 16` when `N` is a multiple of 16. That leaves room for one pointer plus padding.

## Constraints

- No `virtual` functions, and no `std::function`, `std::move_only_function`, `std::any` or smart pointers. Write your own table of function pointers.
- `Capacity` is at least 1.
- Wrapping a null function pointer isn't tested.

## Example

```cpp
auto order = std::make_unique<Order>(1);
InplaceFunction<int(int)> f = [o = std::move(order)](int qty) { return o->id + qty; };
f(10);                                    // 11

InplaceFunction<int(int)> g = std::move(f);
g(20);                                    // 21
static_cast<bool>(f);                     // false

auto big = [data = std::array<char, 64>{}](int x) { return x + data[0]; };
std::is_constructible_v<InplaceFunction<int(int), 48>, decltype(big)>;   // false
```

## Why this matters

Event loops, timers and task queues store callbacks of many different types. `std::function` handles that, but it allocates when a capture outgrows its small internal buffer, which happens silently when somebody adds one more captured variable. It also requires copyable callables. Low-latency code therefore often uses a type like this one, where an oversized capture is a compile error.

In an interview it shows whether you understand what `virtual` does underneath, and whether you can write a constrained constructor that doesn't hijack moves.
