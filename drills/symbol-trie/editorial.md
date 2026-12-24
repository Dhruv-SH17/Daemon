Each node has 26 child slots, a flag for "a symbol ends here", and a count of the symbols that pass through it. The flag is what separates `GOO`, which is only a prefix, from `GOOG`.

Checking for a duplicate before touching the counts keeps `insert` simple. The alternative is to undo the counts on the way back.

Holding the nodes in one vector with 32-bit indices halves the size of the links and keeps the nodes close together. The price is that a reference to a node dies when the vector grows, which is an easy bug to write.

Lookups cost one step per letter, whatever the number of symbols. For whole-symbol lookups alone, a hash map is faster. A trie earns its place when you need prefixes.

**Say it aloud:** "I use a trie when the question is about prefixes. For exact matches I'd hash the symbol, or pack 8 characters into one integer."
