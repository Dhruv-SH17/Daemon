This is `std::vector`, reduced to three functions. The elements sit in one block with room to spare. When there's no room, get a bigger block and move everything into it.

**How much bigger?** Suppose each block is 64 places longer than the last. A million pushes means about 15,600 blocks, and each time everything so far is moved: about 8 billion moves. Now suppose each is twice the last. The old elements moved are 1 + 2 + 4 + ... up to n, which comes to less than 2n. Spread over n pushes, that's under two moves each. Any factor above 1 gives a constant average. A fixed step doesn't.

**Empty places aren't objects.** `new T[capacity]` needs a default constructor, which T may not have. So take raw memory from `std::allocator`, and build each element in its place with `std::construct_at`. Writing `data_[size_] = std::move(value)` instead calls the assignment operator of an object that was never built. For a `std::string`, that means reading garbage as if it were a pointer.

**A moved-from object is still an object.** After the elements have gone to the new block, the old ones must still be destroyed before the memory goes back.

| | Cost |
|---|---|
| `operator[]` | O(1) |
| `push_back` | O(1) amortised, O(n) at worst |
| Memory | Up to twice what's in use, and three times while growing |

**Say it aloud:** "I double, so the moves add up to less than 2n and the average is constant. But one push in a while moves everything, so if you care about the worst case we should talk about that."

Saying that last sentence before you're asked is worth a lot.

**A likely follow-up: what if moving could throw?** Half the elements would be in the new block and half in the old, with no safe way back. `std::vector` copies instead in that case, if it can, so that the old block stays whole until the end.

**Another: why take the value by value?** The caller chooses to copy or to move, and `names.push_back(names[0])` is safe, because the argument is already a separate object when the block is replaced.
