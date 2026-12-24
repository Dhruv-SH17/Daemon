Name the ideas first, then use them. Each concept is one line, and `Encodable` is just their union.

Overlaps are the hard part. `bool` and `char` are integral, and a `std::string` is a range. If two overloads match and neither is more constrained, the call is ambiguous. You can resolve that by excluding cases, as here, or by **subsumption**: when one overload's constraint is written as another concept `&&` something more, the compiler prefers it.

Inside `encode` for scalars, `if constexpr` is simpler than five overloads. The constraint on the outside is still needed. Without it, `encode(3.14)` would match and then fail deep in the body, and generic code couldn't ask whether the call is valid.

**Say it aloud:** "`if constexpr` picks the implementation. The concept decides whether the function exists at all for that type."
