In libstdc++, `std::hash` of an integer is the integer itself. Combining two of those with XOR is a disaster: `(1, 2)` and `(2, 1)` collide, and every key with equal parts hashes to 0.

The two fields fit in 64 bits, so pack them with a shift. No two keys can then collide. That isn't enough on its own. If the low bits depend only on `instrument`, then every account's position in one instrument lands in the same bucket of a power-of-two table. The mixing step spreads every input bit over the whole result.

`std::unordered_map` in libstdc++ uses a prime number of buckets, which hides weak low bits. Most fast hash maps use a power of two, which doesn't. Say which one you're assuming.

`operator== = default` compares member by member. Don't use `memcmp` on a struct with padding, because the padding bytes can differ between equal keys.

**Say it aloud:** "The hash must combine without cancelling, and then mix, because the table may only look at the low bits."
