Signed overflow is undefined, so widen **before** the arithmetic: `std::int64_t{price} * quantity`. Casting the finished product only widens a value that has already overflowed. The same goes for `distance` and `exceeds`.

A shift by the full width of the type is undefined. On x86-64 the hardware uses only the low 6 bits of the count, so `1 << 64` would act like `1 << 0` and give a mask of 0, not all ones.

Reading an `unsigned char` buffer through a `std::uint32_t*` breaks two rules, alignment and strict aliasing. `std::memcpy` breaks neither, and at `-O1` and above GCC turns it into one `mov`.

**Say it aloud:** "I widen the operands first, because the type of the result doesn't affect how the arithmetic is done."
