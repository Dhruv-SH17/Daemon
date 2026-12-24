## Approach

The arena is a block, its capacity, and an offset. `allocate` rounds the next address up to the alignment, checks that the request fits, and moves the offset.

Two details catch people out:

- **Align the address, not the offset.** An offset of 64 is only 64-byte aligned if the block is, and `new` promises just 16 on x86-64 Linux.
- **Check without overflow.** `used + padding + bytes > capacity` wraps around for a huge `bytes`, and the check passes. Comparing `bytes` with what is left can't wrap. The same applies to `n * sizeof(T)` in the allocator.

## The allocator

**Rebinding.** `std::list<int>` needs memory for nodes, not for `int`. It turns `ArenaAllocator<int>` into `ArenaAllocator<Node>` through `std::allocator_traits`, and constructs it with the converting constructor. That constructor must keep the arena.

**Equality** means "memory from one can be freed by the other". For an arena what matters is lifetime: an allocator that wrongly claims to be equal lets a container adopt memory that belongs to another arena, which may be reset or destroyed first.

**Propagation** says what happens to the allocator when containers are assigned or swapped:

| Operation | Here | Without propagation |
|---|---|---|
| Move assignment | propagates | With unequal allocators, elements are moved one by one into new memory: O(n), and it can throw |
| Swap | propagates | With unequal allocators, the behaviour is undefined |
| Copy assignment | doesn't | (This is the default, and what we want) |

Not propagating on copy means that copying data into a long-lived container doesn't quietly tie it to a short-lived arena. `std::pmr::polymorphic_allocator` goes further, and propagates in none of the three cases.

## Complexity

`allocate`, `deallocate` and `reset` are O(1). The cost is memory: nothing is reused until `reset`. A vector that grows inside an arena leaves each of its old buffers behind, which with doubling adds up to about as much again as the final buffer. Call `reserve` first.

## Follow-up questions

- **What happens to the objects on `reset`?** Their destructors don't run. That is fine for trivially destructible types, or for objects whose only resource is memory in the same arena. Otherwise, destroy the containers first.
- **How would you let the arena grow?** Keep a list of blocks and add a bigger one when the current one is full. `std::pmr::monotonic_buffer_resource` works this way.
- **Could `deallocate` ever reclaim memory?** Yes, if the freed range is the last one handed out: move the offset back. This helps a container that frees in reverse order.
- **Why not use `std::pmr`?** It's a good default. One container type works with every memory resource, but each allocation costs a virtual call unless the compiler can see through it. A templated allocator is easy to inline, but becomes part of the container's type.
- **How would you share one between threads?** Better not to. Give each thread its own arena. If you must, an atomic `fetch_add` on the offset works, with some care over alignment and overflow.
