The destructor is the only code that runs on every way out of a scope: falling off the end, `return`, `break` or an exception. So the cleanup goes there, with a flag that says whether it's still wanted.

`std::exchange(other.active_, false)` takes the flag and clears the source in one step. Forgetting to clear it is the classic bug, because both guards then run the cleanup. For a file descriptor, that's a double close.

Declaring a move constructor already stops the compiler from generating copies, but deleting them says so to the reader.

**Say it aloud:** "Moved-from objects are still destroyed, so the move has to leave the source in a state where its destructor does nothing."
