1. **`last_index_of`** reads `v[SIZE_MAX]` when the vector is empty or there's no match, because it runs one step too far. An unsigned index never goes below 0, so counting down needs a different loop. `for (i = n; i-- > 0;)` tests before it decrements, and also handles an empty vector.
2. **`longest_name`** loops with `auto name`, which copies each string. The view points into a copy that dies at the end of the iteration. Use `const auto&`.
3. **`checksum`** overflows a signed `int`. Unsigned arithmetic wraps by definition, so use it for hashes.
4. **`rotate_left`** with `n == 0` shifts right by 32, which is undefined for a 32-bit type. `-n & 31` gives 0 in that case. Compilers recognise this pattern and emit one `rol` instruction.

On x86-64, the shift bug usually gives the right answer, because the hardware masks the count. That's typical: undefined behaviour often works until the compiler or the input changes.

**Say it aloud:** "I'd run this under ASan and UBSan, but they only find what the test inputs reach."
