An adapter translates, and does nothing else. Codes become an `enum`, dollars become whole cents, and "size 0" becomes a call that says what it means. If the vendor changes, or you switch to another, this is the only file to edit.

The trap is the price. `1.15 * 100` is 114.99999999999999 as a `double`, and a cast cuts it down to 114. `std::llround` takes the nearest whole number, for negative prices too. Adding 0.5 before the cast only works for positive ones.

Bad messages are counted instead of silently ignored, so that monitoring can notice when the vendor adds a new side code.

**Say it aloud:** "I keep a vendor's types at the edge. The rest of the system only sees ours, so it can be tested without the vendor's library."
