A plain template accepts any type, and then fails deep in its body with a page of errors. A **concept** states what the type must offer. The second half of this lesson covers `constexpr`, which runs ordinary code while compiling. You should know [Templates, traits and packs](/learn/templates) first.

## Writing a concept

A concept is a named condition on types, checked at compile time:

```cpp
template <class H>
concept TradeHandler = requires(H& h, const Trade& t) {
    h.on_trade(t);                                    // must compile
    { h.position() } -> std::convertible_to<long>;    // and return something suitable
};

template <TradeHandler H>
void run(Feed& feed, H& handler);
```

A `requires(...) { ... }` expression asks "would this compile?" and gives `true` or `false`. Nothing in it runs. The parameters are only names to write expressions with.

You can also attach a condition with a **requires clause**, including on one member of a class template:

```cpp
~Optional() requires std::is_trivially_destructible_v<T> = default;
~Optional() { reset(); }
```

A trap: inside a requires expression, `sizeof(T) == 8;` only checks that the comparison compiles. To check that it's true, write `requires sizeof(T) == 8;`.

## Picking an overload

If one function's constraints include another's and add more, the compiler prefers the stricter one. This is **subsumption**:

```cpp
template <class T> concept Integer = std::is_integral_v<T>;
template <class T> concept SignedInteger = Integer<T> && std::is_signed_v<T>;

void encode(Integer auto v);
void encode(SignedInteger auto v);   // chosen for int
```

It only works through **named concepts**. If you write `std::is_integral_v<T>` out in both places, the compiler treats them as unrelated, and the call is ambiguous.

Compared with `if constexpr`: the constraint decides whether the function exists for a type, and `if constexpr` picks code inside it.

## `constexpr`, `consteval`, `constinit`

| Word | Meaning |
|---|---|
| `constexpr` function | **Can** run at compile time |
| `constexpr` variable | **Must** be computed at compile time, and is const |
| `consteval` function | Every call must be evaluated at compile time |
| `constinit` variable | Initialised at compile time, but can change later |

So a `constexpr` function called with run-time values simply runs at run time. To force the work into the build, assign the result to a `constexpr` variable.

The usual uses are lookup tables, hashes of fixed strings, and `static_assert` checks:

```cpp
constexpr std::array<int, 256> make_table() {
    std::array<int, 256> t{};
    for (int i = 0; i < 256; ++i) t[static_cast<std::size_t>(i)] = i * i;
    return t;
}
inline constexpr auto kSquares = make_table();   // stored in the program, no start-up cost
static_assert(kSquares[12] == 144);
```

Undefined behaviour isn't allowed in a constant expression, so an overflow or an out-of-range index there is a compile error. That makes `static_assert` a good test.

## Values as template arguments

Template parameters can be values: `RingBuffer<Order, 1024>`. The compiler then knows the capacity, and can turn `% 1024` on an unsigned index into a mask.

Since C++20 they can also be objects of simple classes whose members are public. A class that copies a string literal into an array lets you write `symbol<"AAPL">()`. The symbol can become an integer constant, and comparing it takes one instruction.

## Common mistakes

- **Thinking a `constexpr` function always runs at compile time.**
- **Repeating raw traits** in two overloads and expecting the stricter one to win.
- **Constraints that ask too little.** If the body uses `h.position()`, the concept should mention it.
- **Checking syntax but not meaning.** A concept can't tell whether `<` is a sensible ordering.

## In an interview

You may be asked to replace a virtual interface with a concept, or to build a table at compile time. Say what you gain: clear errors, calls that can be inlined, and no start-up work.

Worth saying: "A concept is the interface of a template. `constexpr` on a variable guarantees compile time, and on a function it only allows it."
