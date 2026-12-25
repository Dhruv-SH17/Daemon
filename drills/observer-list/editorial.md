The obvious loop over a `std::vector` breaks in three ways once a callback changes the list:

- **Unsubscribing** erases an element, so the loop skips one or runs past the end.
- **Unsubscribing itself** destroys the `std::function` that's running, along with its captures.
- **Subscribing** can reallocate the vector, which does the same to every callback.

The fix is to **mark now and erase later**. During a publish, `unsubscribe` only clears a flag. New entries go on the end of a `std::deque`, which never moves existing elements when it grows at the end, and the loop stops at the size it began with.

Copying the whole list before each publish is simpler, and handles the last two problems. It still calls a subscriber that was removed before its turn, and it allocates for every event.

**When not to use it:** if there's exactly one listener, known at compile time, call it directly. Observers also hide the flow of control, so "who changes this?" gets harder to answer.

**Say it aloud:** "Any code that calls back into unknown code has to expect that code to call it again."
