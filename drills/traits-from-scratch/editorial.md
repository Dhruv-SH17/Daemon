Every trait has the same shape: a general template that gives the default answer, and specialisations that match a pattern. The compiler picks the most specific one that fits.

The `const` cases show how patterns bind. `const T` matches `const int`, and also `int* const` with `T = int*`. It doesn't match `const int*`, because there the `const` belongs to the thing pointed at.

A variable template like `is_same_v` can be specialised directly. A type alias can't, so `remove_reference_t` needs a helper struct with a member called `type`. The `typename` before it tells the compiler that the dependent name is a type.

**Say it aloud:** "Partial specialisation is pattern matching on types."
