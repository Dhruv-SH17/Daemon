A `vector` in the order of arrival gives the output order for free, and `std::erase_if` removes what fired in one pass while keeping the rest in order. Every operation is O(n). With a few hundred alerts that's well under a microsecond or so, and the code is short enough to be obviously right.

An interviewer who says "a few hundred" is telling you not to build an index. Say what would change your mind, then move on: finishing this part quickly leaves time for what comes next.

The predicate given to `erase_if` is called exactly once per element, and for a `vector` it goes from front to back, so recording ids inside it is safe.
