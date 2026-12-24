## Task

Comparing two 8-character symbols is one instruction if they're packed into an integer. Do the packing at compile time, so that `symbol<"AAPL">()` is just a constant.

```cpp
constexpr std::uint64_t pack(std::string_view s);   // precondition: 1 to 8 characters

template <std::size_t N> struct FixedString;        // usable as a template parameter

template <FixedString S>
    requires /* 1 to 8 characters */
consteval std::uint64_t symbol();                   // pack of S
```

## Requirements

- `pack` pads the text on the right with spaces to 8 characters. The first character goes in the most significant byte.
- So for ASCII symbols, `pack(a) < pack(b)` exactly when the padded text of `a` sorts before that of `b`.
- `symbol<"...">()` gives the same value as `pack`, and can be used as a `case` label.
- An empty symbol, or one longer than 8 characters, fails the constraint. So `requires { symbol<S>(); }` is `false`.

## Example

```cpp
switch (pack(field)) {
    case symbol<"AAPL">(): /* ... */ break;
    case symbol<"MSFT">(): /* ... */ break;
}
```
