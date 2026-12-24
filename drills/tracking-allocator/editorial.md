A minimal allocator needs `value_type`, `allocate`, `deallocate`, a converting constructor and `operator==`. `std::allocator_traits` fills in the rest.

- **The converting constructor** matters because a `std::map<int, double>` never allocates a bare pair. It converts your allocator into one for its own node type, a process called *rebinding*.
- **Equality** answers one question: can memory from one be freed through the other? A container checks it before stealing a buffer in a move assignment. If you always return `true`, the vector takes the pointer, and the free is charged to the wrong record. With a real arena, that would hand memory back to the wrong arena.
- When the allocators differ, the vector has to move its elements one at a time. That's a surprise to people who believe that moving a vector is always O(1).

**Say it aloud:** "Allocator equality means interchangeable for deallocation."
