A template parameter can be a class since C++20, if the class is **structural**: roughly, all its members are public and are themselves simple types or arrays of them. A pointer to a string literal isn't allowed, so `FixedString` copies the characters.

`FixedString S` in the template header has no `<N>`. The compiler deduces `N` from the literal, using class template argument deduction.

The constraint turns a bad symbol into "no matching function" at the call. A `static_assert` in the body would also stop the build, but a `requires` test couldn't detect it.

Putting the first character in the top byte means one integer comparison sorts like the text. Copying the bytes with `memcpy` on a little-endian machine is faster at run time and fine for equality, but the order is then wrong.

**Say it aloud:** "The comparison becomes one integer compare, and the constant is in the instruction, so there's no string at run time."
