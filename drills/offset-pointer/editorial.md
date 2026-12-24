The distance between two objects in one mapping is the same in every process, so it's safe to store. An address isn't.

The defaulted copy constructor is the trap. It copies the distance, but the copy lives somewhere else, so it points somewhere else too. For the same reason the type can't be trivially copyable, and you can't `memcpy` one node out of the block on its own.

The simpler and more common design is an **index** into an array in the region, such as a 32-bit slot number. It's smaller, easy to bounds-check, and can be copied freely. Use offsets when the region holds objects of different types.

Virtual functions have the same problem: the hidden table pointer is an address, so never put polymorphic objects in shared memory.

**Say it aloud:** "Nothing in shared memory may contain an address, so I use indices or self-relative offsets."
