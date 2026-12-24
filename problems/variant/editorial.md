## Approach

The object is a buffer and a tag. `alignas(Ts...)` picks the strictest alignment, and the buffer is as long as the largest type. The tag says which type is alive there, with one spare value that means none.

Nearly every operation needs the same step: turn the tag, known at run time, into a type, known at compile time. `with_type` does that once. The fold compares a counter with the tag, and calls `f` with the matching type.

## Assignment

| Left and right | Action |
|---|---|
| Same type | `T`'s `operator=` |
| Different types, copy | Copy into a temporary, then move-assign from it |
| Different types, move | Destroy the left, then move-construct |
| Right has no value | Destroy the left |

The temporary is what gives the guarantee. The copy may throw, but it happens while the old value is still alive. Moves never throw, by the constraints, so the second half is safe.

`emplace` can't work like that, because it must build the value in place, where the old one is. So it can fail after the old value has gone. That's the origin of `valueless_by_exception` in `std::variant`. Setting the tag only after the constructor returns keeps the destructor honest.

## Visit

`visit` indexes a `static constexpr` table of function pointers, one instantiation of `call` for each type. That's O(1) whatever the number of types. In return, the compiler often can't inline through the table. A `switch` gives the optimiser more to work with, and recent versions of libstdc++ use one for small variants.

`Overloaded` inherits from every lambda. The `using Fs::operator()...` line is needed because names inherited from several bases don't overload each other.

## Complexity

Every operation is O(1), plus the cost of the type's own operations. The fold in `with_type` is linear in the number of types, but the compiler usually turns it into a jump or a short chain of comparisons.

## Follow-up questions

- **`std::variant` or virtual functions?** A variant suits a closed set of types and an open set of operations. The values are stored inline and need no common base. Virtual functions suit an open set of types. With a variant, every slot is as big as the largest type.
- **Is `visit` faster than a virtual call?** Not by itself: both end in an indirect branch or a switch, and both suffer when the order of types is unpredictable. The gain comes from having the data inline, and from inlining if the compiler manages it.
- **How could you guarantee there's always a value?** Keep two buffers and switch between them, or require a type that can be constructed without throwing. Boost's variant chose the first kind of answer.
- **Why `std::launder`?** The storage is reused for objects of different types. `launder` tells the compiler to forget what it assumed about the object at that address.
- **How would you visit two variants at once?** Index a table of size `n * m`, or nest two visits.
