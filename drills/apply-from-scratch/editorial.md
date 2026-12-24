You can't loop over a tuple, because each `std::get<I>` has a different type. Instead, you create a pack of indices `0, 1, 2, ...` and expand `std::get<I>(t)...` in one go.

`std::make_index_sequence<n>` is a type that carries those numbers. Passing one to a templated lambda lets the compiler deduce `I...`. Before C++20, you'd write a separate helper function instead.

`std::get<I>(std::forward<Tuple>(t))` forwards the same tuple several times, which looks like a use after move. It's fine: forwarding is only a cast, and each `get` touches a different element.

**Say it aloud:** "An index sequence turns a number into a pack, and a pack can be expanded into arguments."
