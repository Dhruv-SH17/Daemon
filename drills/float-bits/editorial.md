**Reading the bits.** `*reinterpret_cast<std::int64_t*>(&x)` breaks the **strict aliasing** rule: the compiler may assume that an `int64_t*` never points at a `double`, and reorder or drop accesses based on that. `std::bit_cast` and `std::memcpy` are defined, and compile to the same single instruction. `memcpy` also handles misaligned addresses.

**The key.** An IEEE 754 double is a sign bit followed by a magnitude. Positive doubles therefore already sort like integers. Negative ones sort backwards, so subtracting their bits from the minimum turns them round. `-0.0` has only the sign bit set, so it maps to 0.

**The distance.** The keys of `-inf` and `inf` are further apart than a signed 64-bit integer can hold. Unsigned subtraction gives the right answer.

An absolute tolerance is usually better for prices, because ulps are tiny near zero. Better still, store prices as integer ticks.

**Say it aloud:** "I'd use `bit_cast`, because type punning through a pointer violates strict aliasing."
