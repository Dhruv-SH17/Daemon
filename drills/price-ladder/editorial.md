Most changes happen at or near the best price. With the best price at the back, those changes move few or no elements. With it at the front, every new best price would shift the whole vector.

The `worse` helper keeps the side in one place. Without it, each function ends up with two nearly identical branches, and sooner or later one of them is wrong.

An insert is O(n) on paper. With 50 levels of 16 bytes, the whole side is 800 bytes, or 13 cache lines, and moving part of that takes a few nanoseconds. A `std::map` does fewer steps, but each one can be a cache miss.

**Say it aloud:** "I keep the best price at the back, because that's where the updates are, and the shift is a short `memmove`."
