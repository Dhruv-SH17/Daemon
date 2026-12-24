## Approach

Keep an aligned array of bytes, the index of the oldest item, and the number of items. The newest item goes in slot `(head + size) % Capacity`.

Storing the size avoids the classic ambiguity. With only `head` and `tail`, `head == tail` could mean full or empty, so you'd have to waste a slot or let the counters run freely. Free-running counters are ideal for a power-of-two capacity, but give the wrong slots for other capacities if they ever wrap around.

## Object lifetimes

`alignas(T) std::byte storage_[...]` gives memory but no `T` objects. `std::construct_at` starts a lifetime, and `std::destroy_at` ends one.

- **Don't assign to an empty slot.** `slot = value` calls the assignment operator on an object that isn't there. For a `std::string`, that frees or writes through garbage pointers.
- **Destroy when an item leaves.** A moved-from object still exists. If `try_pop` only moves the value out, the next construction overwrites a live object, and its destructor never runs.
- **`std::launder`.** The pointer from `reinterpret_cast` formally refers to a byte, not to the `T` created there. `std::launder` returns a pointer to the object. It normally generates no code.

## Exception safety

`try_emplace` constructs first and updates the size second, so a throwing constructor leaves the buffer as it was.

`push_overwrite` takes its argument by value. Any throwing copy happens before the function's body starts, and the move inside can't throw. It also makes `r.push_overwrite(r[0])` safe. If the parameter were a `const T&`, dropping the oldest item would destroy the very object being pushed.

Every operation is O(1), except `clear` and the destructor, which are O(n).

## Follow-up questions

- Does the wraparound method matter? `%` by a variable costs a division. With a constant capacity the compiler can use cheaper instructions, and a power of two needs only a mask. The conditional subtraction here works for any capacity.
- Why return `std::optional<T>` rather than fill a `T&`? The caller of a `T&` version needs an existing `T` to assign to, which is awkward for a type without a default constructor. The cost is a flag and a move.
- How would you add a move constructor? Move-construct each item into the new buffer, then clear the source. It's O(n), since the items are inside the object.
- What changes for one producer thread and one consumer thread? Both would write the shared `size_`, so replace it with two atomic indices, each written by one side. Overwriting also becomes hard, because the producer would be destroying an item that the consumer may be reading.
