A `constexpr` function is ordinary code that the compiler is also able to run. Since `kCrcTable` is a `constexpr` variable, its initialiser **must** run during compilation, and the finished table goes into the program's read-only data.

`crc32` is `constexpr` too, but the word only means "can be used in a constant expression". Called with a run-time string, it runs at run time. If you want to force compile time, assign the result to a `constexpr` variable or mark the function `consteval`.

Undefined behaviour isn't allowed in a constant expression, so the compiler has to reject it. That makes `static_assert` a cheap way to test this kind of code: an out-of-range index is a compile error.

**Say it aloud:** "`constexpr` on a variable guarantees compile time. On a function, it only allows it."
