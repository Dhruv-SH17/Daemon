The document is small, so have it. A `std::string` does the work: `insert` for typing, and `substr` then `insert` for a copy. Reading is O(1), and an edit is O(n) because the rest of the text moves.

**Two places to slip**

- **Take the piece out before you paste.** If you copy character by character into the string that you're reading from, and the paste lands inside the range, you start reading what you've just written.
- **Check the range without overflow.** `from + length <= size()` looks right, but the sum can go past the largest `std::int64_t`, which is undefined behaviour. Once you know that `from` is between 0 and `size()`, compare `length` with `size() - from`, which can't overflow.

**Say it aloud:** "The time and the memory depend on how long the document is. That's fine at this size, and it's the first thing I'd worry about if it grew."

**Follow-up: what if someone types in the middle of a long file all day?** Real editors don't move the whole text for each key. One way is a gap buffer: an array with a hole at the cursor, so that typing fills the hole. Another is a list of pieces that point into text that never moves.
