Two things are needed, and people often forget the second. Group the hot members at the front, and align the struct to 64 bytes so that "the first 64 bytes" really is one cache line. `new` and `std::vector` respect the larger alignment since C++17.

The size grows from 112 to 128 bytes, and it's still faster. What counts is the lines that the fast path loads, not the size of the object.

There's room for 19 more bytes on the hot line, so leave a comment that says so. A `static_assert` on the last hot offset stops the next person from pushing something off it.

If the fast path loops over many instruments, go further, and keep the hot members in an array of their own. Then the cold data doesn't sit between them.
