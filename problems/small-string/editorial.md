## Approach

The layout is the one libstdc++ uses for `std::string`:

| Bytes | Member |
|---|---|
| 0 to 7 | Pointer to the characters, either in this object or on the heap |
| 8 to 15 | Size |
| 16 to 31 | A union of 16 inline characters and the heap capacity |

The capacity is only needed for heap strings, and the inline buffer only for short ones, so they share space. The string is inline when the pointer points to its own buffer.

## Where the bugs are

- **Moving a short string.** Copying the pointer leaves the new string pointing into the old object. Each string must point to its *own* buffer. This also means the type can't be relocated with `memcpy`.
- **Appending part of yourself.** On growth, copy the argument before you free the old buffer. For an inline string, also copy it before you write the heap capacity, because that overwrites the inline characters.
- **Copy assignment.** If you free the old buffer before allocating the new one and the allocation throws, the string is left broken. Allocate first.
- **`memcpy` with a null pointer.** This is undefined behaviour in C++20 even when the length is zero, and an empty `string_view` may hold a null pointer.

## Complexity

`append` is amortised O(length of the argument), because the capacity doubles. A move is O(1). For a short string it copies the inline characters, which is no cheaper than copying the string.

## Trade-offs

- **Pointer to self, or a flag?** With the pointer, `c_str()` and `operator[]` need no branch. The price is 8 bytes and a type that can't be relocated bytewise. libc++ stores a flag bit instead, and fits 22 characters into 24 bytes, but tests the flag on every access.
- **Inline size.** A bigger buffer avoids more allocations, but makes every object larger, so fewer fit in a cache line. If your symbols are at most 8 characters, a plain 8-byte array beats all of this, and can be compared as a single integer.

## Follow-up questions

- **Is `std::move` on a short string cheaper than a copy?** No. The characters are in the object, so they have to be copied either way.
- **Does moving invalidate `c_str()` pointers?** For a short string, yes. For a long string this class keeps the same buffer.
- **How would you get to 23 inline characters in 24 bytes?** Use the last byte to store `23 - size`. It becomes 0 for a full buffer, so it doubles as the null terminator. The heap layout needs a flag in that same byte.
- **Why did `std::string` drop copy-on-write?** C++11's rules on when references and iterators may be invalidated rule it out, and atomic reference counting is slow when threads share strings.
