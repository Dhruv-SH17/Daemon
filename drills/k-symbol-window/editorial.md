This is the standard "longest window" shape: extend on the right, and shrink from the left while the window is invalid. After the inner loop the window is valid, so measure it there.

It works because validity is **monotonic**. If a window has too many symbols, every window that contains it does too, so `left` never needs to move back.

Erase a symbol when its count reaches zero. Otherwise `counts.size()` never falls, and it stops meaning "symbols in the window".

**Complexity:** O(n) expected. `left` and `right` each move forward at most n times. Space is O(k).
