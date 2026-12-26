**What do you really need?** To find what differs, you'd have to know the ids. To learn **whether** something differs, you don't. So look for a small number that depends on the whole set.

**Narrow it down.** The servers see ids in different orders, so the way of combining them mustn't depend on order. Ids also get removed, so it must be possible to undo. That rules out hashing the ids one after another, and it rules out keeping a maximum. Addition and XOR both work.

**Attack your own idea.** Try XOR of the ids. `1 ^ 2 ^ 3` is 0, the same as an empty set. Try the sum: `{1, 6}` and `{3, 4}` both give 7. Keep the count, the sum and the XOR? Then `{1, 4, 6, 7}` and `{2, 3, 5, 8}` match on count and sum, and larger sets match on all three. Adding the sum of squares only makes the failing sets a little larger: for any number of powers, there are sets of small whole numbers that match on all of them. The tests use some.

You could keep patching, but the failures have one cause: ids have patterns, and simple arithmetic keeps the patterns.

**Remove the patterns first.** Scramble each id with a good hash function, then XOR the results. Now each id adds 64 bits that look random. For two different sets to match, the scrambled values of everything that differs must XOR to exactly 0. For values that look random, that's one chance in 2^64.

```cpp
void add(std::uint64_t id) { mixed_ ^= mix(id); }
```

Removing is the same operation, since XOR undoes itself. Adding the scrambled values and subtracting on removal works just as well. All of it is O(1), in 8 bytes.

**Three easy mistakes**

- `std::hash<std::uint64_t>` usually returns its argument, so it scrambles nothing.
- Multiplying each id by a large constant, then adding, isn't a scramble either: the total is the constant times the raw sum.
- Some scramblers turn 0 into 0. Then adding id 0 can't be seen. Adding a constant first avoids it.

**Say aloud** that it can't be perfect. There are far more possible sets than 64-bit numbers, so some different sets must share a summary. What you can choose is how unlikely that is, and that nobody meets it by accident.

**Follow-up: what if somebody wants to fool you?** This `mix` is public and can be reversed, so a determined person could build two sets that match. Use a keyed cryptographic hash and a longer total, added rather than XORed, since XOR is easier to attack by solving equations.
