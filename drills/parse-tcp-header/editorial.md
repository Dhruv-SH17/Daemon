The options are a small type-length-value list, the same shape as many exchange protocols. The rule for walking one safely: read the length, check it's at least the minimum **and** at most what's left, then advance by it.

A length of 0 is the classic attack. A parser that trusts it never advances, and hangs. Real network stacks have had this bug.

Two facts from the options that interviewers like:

- MSS and window scale are only sent in SYN segments. If your capture starts after the handshake, you can't know the scale, and the window you print may be wrong by a factor of 128 or more.
- The window field has 16 bits, so without scaling at most 65,535 bytes can be in flight. That's far too little for a long, fast link.
