## Approach

Split the job in two. A small `Buffer` struct owns raw memory and nothing else. `Vector` owns the objects living in it. Whenever a constructor throws, `Buffer`'s destructor frees the memory, so the remaining cleanup code only has to deal with objects.

When the vector is full, `emplace_back` works in this order:

1. Allocate a bigger buffer.
2. Construct the **new** element in its final slot. The old buffer hasn't been touched yet, so the arguments may refer to elements in it.
3. Move or copy the old elements across.
4. Destroy the old elements, and swap the buffers. Nothing here can throw.

If step 2 or 3 throws, destroy what was built in the new buffer and rethrow. The old buffer was only read from, so the vector is unchanged. "Do the risky work on the side, then commit with operations that can't throw" is the general recipe for the strong guarantee.

## Why `move_if_noexcept`

Moving modifies its source. If the third move out of ten throws, two old elements have been emptied, and moving them back might throw as well. A copy leaves the source alone, so a failed copy can always be rolled back. `std::move_if_noexcept` therefore picks:

| `T` | Growth uses | Strong guarantee |
|---|---|---|
| `noexcept` move | move | yes |
| Move may throw, copyable | copy | yes |
| Move may throw, not copyable | move | no |

This is why move constructors should be marked `noexcept` whenever that is true.

## Complexity

With doubling, `n` calls to `push_back` relocate fewer than `2n` elements in total, so each call is amortised O(1). Growing by a fixed amount makes it O(n) per call. The worst single call is still O(n), which is why latency-sensitive code calls `reserve` at start-up.

## Trade-offs

- **Copy and swap** in the copy assignment gives the strong guarantee, but always allocates. `std::vector` can reuse the existing buffer, and only promises the basic guarantee there.
- **Growth factor.** Doubling means fewer reallocations. A factor of 1.5 wastes less memory, and lets an allocator eventually reuse the blocks freed earlier. libstdc++ and libc++ use 2, and MSVC uses 1.5.

## Follow-up questions

- **When could you use `memcpy` or `realloc` to grow?** When `T` is trivially copyable. Many other types, such as `std::unique_ptr`, could be relocated with `memcpy` in practice, but C++20 has no way to say so.
- **Why not `new T[capacity]`?** It default-constructs every slot, so `T` needs a default constructor, and `push_back` has to assign over an existing object.
- **What does `push_back` invalidate?** If it reallocates, every pointer, reference and iterator to the elements. Otherwise only the end iterator.
- **Why does plain `::operator new(bytes)` fail for `alignas(64)` types?** It only guarantees `__STDCPP_DEFAULT_NEW_ALIGNMENT__`, which is 16 on x86-64 Linux. `std::allocator` uses the overload that takes a `std::align_val_t` when it needs to.
