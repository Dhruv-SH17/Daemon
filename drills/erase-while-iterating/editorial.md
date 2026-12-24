**Map.** `erase(it)` destroys the node, so `++it` afterwards reads freed memory. `it = erase(it)` gives you the next one. Only step forward yourself when you didn't erase.

**Vector.** The same loop is correct for a vector, but each `erase` shifts everything after it, so the total is O(n²). `remove_if` moves each survivor once to its final place, and one `erase` drops the leftovers. That's the **erase-remove idiom**. `remove_if` alone doesn't change the size.

In C++20, `std::erase_if(orders, predicate)` does the right thing for both containers. Know what it replaces, because that's what gets asked.

**Say it aloud:** "Erasing invalidates the iterator, so I continue from the one that `erase` returns."
