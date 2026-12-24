## Prerequisites

**What you should already know**

- How to use `std::variant` and `std::visit`
- Placement new, and calling a destructor by hand
- Parameter packs and fold expressions

**What to study first**

- [`std::variant`](https://en.cppreference.com/w/cpp/utility/variant), including what "valueless by exception" means
- [Pack expansion](https://en.cppreference.com/w/cpp/language/parameter_pack), which works inside `alignas` and `using` too
- In Daemon: the lesson [Templates](/learn/templates), then problem 27, Implement Optional

## Task

Implement `Variant<Ts...>`, which holds a value of exactly one of the types `Ts...`, inside the object. Add `Overloaded`, which builds one visitor out of several lambdas.

```cpp
template <class... Ts>
class Variant {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Variant();                                 // holds a value-initialised first type
    template <class T> Variant(T&& value);     // T, without const or reference, must be one of Ts
    Variant(const Variant& other);
    Variant(Variant&& other) noexcept;
    Variant& operator=(const Variant& other);
    Variant& operator=(Variant&& other) noexcept;
    ~Variant();

    template <class T, class... Args> T& emplace(Args&&... args);

    std::size_t index() const noexcept;        // position in Ts, or npos if there's no value
    template <class T> bool holds() const noexcept;
    template <class T> T* get_if() noexcept;             // nullptr if it holds something else
    template <class T> const T* get_if() const noexcept;
    template <class T> T& get();                         // throws std::bad_variant_access instead
    template <class T> const T& get() const;

    template <class F> decltype(auto) visit(F&& f);        // calls f with the value, as an lvalue
    template <class F> decltype(auto) visit(F&& f) const;
};

template <class... Fs> struct Overloaded;      // Overloaded{lambda1, lambda2, ...}
```

## Requirements

**Storage**

- Nothing is allocated. `sizeof(Variant<Ts...>)` is at most the largest `sizeof` plus the largest `alignof` in `Ts`.
- Every value that is constructed is destroyed exactly once, as its own type.
- `Variant` is trivially destructible exactly when all of `Ts` are.

**Construction and assignment**

- The converting constructor only accepts an exact match. `Variant<int, std::string>` can't be constructed from a `const char*`, and `std::is_constructible` must report that.
- If both sides hold the same type, assignment uses that type's assignment operator.
- If they differ, the old value is destroyed and the new one is constructed. If **copying** the right-hand value throws, the left side keeps its old value.
- Assigning from a `Variant` without a value leaves the left side without one.
- A moved-from `Variant` still holds the same type, with a moved-from value.
- Self-assignment by copy changes nothing.

**`emplace`** destroys the old value first, then constructs a `T` from `args`. If that throws, the exception is passed on and there's no value: `index()` is `npos`.

**`visit`** returns exactly what `f` returns, including references. `f` returns the same type for every alternative. Without a value, `visit` throws `std::bad_variant_access`.

**`Overloaded`** can be called with whatever any of its callables accept.

## Constraints

- `Ts` are 1 to 250 distinct, non-const object types. The first is default-constructible.
- All are copyable, unless nothing copies the `Variant`. Moving and destroying them never throws.
- The arguments of `emplace` don't refer to the current value.
- `constexpr` support isn't required.

## Example

```cpp
Variant<int, std::string> v;       // holds the int 0
v = std::string("filled");
v.index();                         // 1
v.get<int>();                      // throws std::bad_variant_access

v.visit(Overloaded{
    [](int code) { return code; },
    [](const std::string& text) { return static_cast<int>(text.size()); },
});                                // 6
```

## Why this matters

A variant is the usual way to pass messages of several kinds through a queue: no allocation, no common base class, and the compiler complains if a visitor misses a case. Knowing what `visit` compiles to lets you argue about its cost. It's an indirect call through a table, or a switch, so it can be mispredicted just as a virtual call can.

The interview value is in the lifetimes. There are three states to get right (same type, different type, no value), and an exception can arrive in the middle of any change.
