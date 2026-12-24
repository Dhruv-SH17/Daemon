There were three bugs:

1. **`if` instead of `while`.** One large message can let several small ones go. With `if`, the window shrinks by one at most, so it stays too long.
2. **`int sum`.** The total can reach 2 x 10^14, which doesn't fit in 32 bits.
3. **No "not found" value.** Starting `best` at `sizes.size()` makes "no answer" look like "the whole array".

Notice the difference from a *longest* window. There, you shrink while the window is **invalid** and measure afterwards. For the *shortest*, you shrink while it's still **valid** and measure inside the loop.

It relies on sizes not being negative, so that dropping a message never raises the sum.
