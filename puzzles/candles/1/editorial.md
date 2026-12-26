Keep a `vector` of candles in the order they were lit, each with the seconds it has left. A tick takes one off each, and removes those that reach zero.

Everything is O(n), and that's fine. "A few dozen" tells you not to build anything clever. Say when it would stop being fine ("with a hundred thousand candles, I'd look at this again") and move on.

**The one trap** is how you remove. Swapping the dead candle with the last one is quicker, but it changes the order of the rest, and a later answer then comes back in the wrong order. `std::erase_if` keeps the order.

A detail to know: the test that you give to `std::erase_if` may look at an item, but not change it. So take a second off each candle in a loop first, and only then remove.

**Say it aloud:** "I'll keep what's left for each candle and take one off each second. It's O(n) per tick, which is nothing for a table this size."

**Follow-up: what did you have to ask?** The order of candles that go out together, and whether an id can be used again. Neither can be guessed, and both change the code.
