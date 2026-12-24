There are five hidden copies:

1. The constructor and `add_tag` take a `std::string` by value, then copy it. The parameter has a name, so it's an lvalue until you write `std::move`.
2. The move constructor reads `other.text_` without `std::move`, for the same reason. It's a copy constructor in disguise.
3. It isn't `noexcept`, so `std::vector` uses the real copy constructor when it grows, to keep its strong exception guarantee.
4. There's no move assignment. Declaring a destructor or a copy operation stops the compiler from writing one, so `b = std::move(a)` quietly copies.

The best fix is to delete all of them. This is the **rule of zero**: if every member manages itself, declare no special members, and the compiler writes correct, `noexcept` moves.

**Say it aloud:** "An empty destructor isn't harmless. It switches off the implicit moves."
