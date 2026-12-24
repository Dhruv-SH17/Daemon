This format is compact, and simple to apply: shift, then write. Ten levels of 16 bytes are 160 bytes, so shifting them is a few nanoseconds.

It has two traps:

- **A full side.** The insert must drop the last level, not write past the end. Later, when a level is removed, the exchange sends the one that comes back into view as a separate insert at the bottom.
- **It only works if you've applied everything.** After one lost message, "position 3" means something else, and each later update makes the damage worse. Checking the price order catches many such cases early.

An update that carries the price itself doesn't depend on position, so it's more robust. That's how the [Sorted-Vector Price Ladder](/drills/price-ladder) works.

**Say it aloud:** "I validate before I mutate. If an update can't be right, I stop trusting the book and ask for a snapshot."
