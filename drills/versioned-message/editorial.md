The header says how long the body is, and that one number gives you compatibility in both directions:

- **An old message.** The body is shorter, so the newer fields aren't there. Compare each field's end with the length, and keep the default if it doesn't fit.
- **A future message.** The body is longer than you know about. Read what you know, and move on by `block_length`, never by your own idea of the size.

Casting the pointer to a struct fails in three ways. The compiler's padding doesn't match the wire (here `match_id` is at 13 on the wire and at 16 in the struct), the address may be misaligned, and reading a type that isn't there breaks the aliasing rules. A `memcpy` of a fixed size compiles to a plain load, so the safe way costs nothing.

This is close to how Simple Binary Encoding (SBE), used by several exchanges, handles versions.

**Say it aloud:** "I advance by the length on the wire, so a new field at the end can't break an old reader."
