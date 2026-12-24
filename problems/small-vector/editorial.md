## Approach

`data_` always points at the elements, wherever they are. Reads, `push_back` with spare room, `pop_back` and `clear` then work the same in both cases. Only three functions ask which case it is: freeing, moving, and `is_inline` itself.

## Moving

| Source | What happens | Cost |
|---|---|---|
| On the heap | Take the pointer, and point the source back at its own buffer | O(1) |
| Inline | Move each element, then destroy the originals | O(size), at most `N` |

Taking an inline pointer is the classic bug. It points **into the source object**, so it dangles when the source goes. The compiler's default move has exactly this bug, and so does a plain `std::swap` of the members.

## Growth

The new element is constructed in the new array first. At that point nothing has changed, so if the constructor throws, you free the new array and the vector is as it was. The old elements are also still alive, so `push_back(v[0])` reads a valid object. After that, only moves remain, and they can't throw.

If the elements moved first, `value` could refer to a moved-from element, or to freed memory.

## Copying

The copy constructor delegates to the default one. Once a delegated constructor has finished, the object counts as constructed, so an exception in the body runs the destructor. That frees the copies made so far, with no `try` block.

Copy assignment builds a complete copy, then move-assigns it. If the copy throws, the target hasn't been touched.

## Complexity

`push_back` is amortised O(1). Access costs the same as `std::vector`: one load of `data_`, then the element. For inline elements, that load and the data are often on the same cache line.

## Follow-up questions

- **How do you choose `N`?** Measure the sizes in production and cover most of them, perhaps 95%. A large `N` wastes memory and cache in every object that doesn't use it, and makes moves slower.
- **When is it worse than `std::vector`?** When it's usually bigger than `N`, because the inline space is then dead weight. Also when the vectors themselves are moved a lot, as inside another growing vector.
- **What breaks for callers used to `std::vector`?** Moving or swapping invalidates pointers and iterators if the elements are inline. `std::vector` keeps them valid.
- **Could you store the capacity in the inline buffer?** Yes. While inline, the capacity is always `N`, so a union of the capacity and the buffer saves a word.
- **How would you stop every `N` producing its own copy of the code?** Move the shared part into a base class that doesn't depend on `N`, as LLVM's `SmallVectorImpl` does. Functions can then take a reference to the base.
