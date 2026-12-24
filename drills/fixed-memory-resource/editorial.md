`memory_resource` has a non-virtual public interface, `allocate`, which calls your private virtual `do_allocate`. The container's type is `std::pmr::vector<int>` whichever resource it uses, so functions don't need to be templates. The price is one virtual call per allocation, which is small beside a heap allocation.

`(0 - address) & (align - 1)` is the padding: how far the address is short of the next multiple. The unsigned subtraction is well defined.

Taking back the last block costs one comparison, and it covers the stack-like case where a temporary is made and dropped. A growing vector isn't that case, because it allocates the new array before it frees the old one. So reserve up front, or the old arrays stay as dead space in the buffer.

**Say it aloud:** "The allocator is part of the container's type, but a memory resource is a run-time choice."
