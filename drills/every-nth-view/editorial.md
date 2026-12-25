The whole difficulty is in `++`. With 5 items and a step of 3, the last step has only 2 items left. Moving a vector's iterator past its end is undefined behaviour even if you never read it, and the loop would also miss the end and carry on. So the iterator keeps the end, and `std::ranges::advance(it, n, last)` stops there. For a random access range it takes constant time, and for a list it steps.

`std::default_sentinel` is a neat end marker when the iterator can tell for itself that it has finished.

If the compiler says that a concept isn't satisfied, check the usual gaps: no `value_type`, no `difference_type`, no default constructor, or a postfix `++` that returns nothing.

**Say it aloud:** "Each iterator knows where the end is, because the last step may be shorter than the rest."
