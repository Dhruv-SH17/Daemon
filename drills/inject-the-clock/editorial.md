Time is an input like any other, so take it as one. The default argument keeps production code unchanged, and a test passes a lambda that reads a variable. A test of an hour's silence then takes microseconds, and gives the same result every time.

`std::optional` separates "never" from "at time zero". A special value such as `Time{}` would be mistaken for a real one.

The cost is an indirect call of about a nanosecond or two. Reading the clock costs far more, at roughly 20 to 50 ns. If even that mattered, a template parameter would let the compiler inline it.

**Say it aloud:** "I'd pass in the clock. A test that sleeps is slow, and fails when the machine is busy."
