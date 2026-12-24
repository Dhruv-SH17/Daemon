The compiler's own copy would copy the pointer, so two objects would free one array. Owning a raw resource means writing all five.

- **Move** takes the pointer and leaves `nullptr` behind. `delete[] nullptr` does nothing, so the source can still be destroyed.
- **Copy assignment** uses copy-and-swap. The copy can throw, but it happens before the target changes. The swap can't throw. The old array is freed when `copy` goes out of scope.
- **Self-assignment** needs no `if`. Deleting the old array first, then copying from `other`, is what breaks when both are the same object.

The cost of copy-and-swap is one allocation even when the old array is big enough. `std::vector` reuses its buffer instead, and gives up the strong guarantee.

In real code, prefer the rule of zero: hold a `std::vector<double>` and write none of the five.

**Say it aloud:** "Do everything that can throw first, then commit with operations that can't."
