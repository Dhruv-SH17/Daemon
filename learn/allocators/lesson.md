A call to `malloc` usually takes tens of nanoseconds. Now and then it takes microseconds, because it needs a lock or more memory from the kernel. Trading systems care about that bad case, so the hot path normally allocates nothing.

## Why `malloc` is unpredictable

A general allocator must handle any size, any order of frees and any thread. Usually it pops a block from a list private to the thread. The slow cases hurt:

- The list is empty, so it goes to a shared structure or asks the kernel.
- The first write to each new 4 KiB page causes a **page fault**. `reserve` doesn't avoid that. You have to touch the memory in advance.
- **Fragmentation**: free blocks scattered between live ones can't be returned to the kernel.

Special allocators win because they know something: the size, the order of frees, or that everything dies together.

## Bump arena

Take one big block. To allocate, round the cursor up to the alignment, then move it forward. You can't free one object, only reset the whole arena. It suits work with a clear end, such as handling one message.

Know the rounding by heart. `align` is a power of two:

```cpp
std::uintptr_t aligned = (address + align - 1) & ~(align - 1);
```

**Alignment** means that an address is a multiple of `alignof(T)`. Misaligned access is undefined behaviour in C++, even where the hardware allows it.

## Object pool

If every object has the same size, you can free them one at a time too. Cut a block into slots and link the free ones into a list. The link lives **inside the free slot**, so it costs nothing. Allocating pops, freeing pushes, and both are O(1). The last slot freed is reused first, so it's probably still in the cache.

| | Arena | Pool | `malloc` |
|---|---|---|---|
| Sizes | Any | One | Any |
| Free one object | No | Yes | Yes |
| Cost | A few instructions | A few instructions | Good average, long tail |

## Standard allocators

A container's **allocator** needs `value_type`, `allocate(n)`, `deallocate(p, n)`, a converting constructor and `==`. Two parts surprise people:

- **Rebinding.** `std::map<int, Order>` allocates tree nodes, not pairs. It converts your allocator into one for its node type, using the converting constructor.
- **Equality** means "can one free the other's memory?" By default, if two vectors' allocators differ, a move assignment can't take the array. It moves the elements one by one, which is O(n).

The drawback is that the allocator is part of the container's type.

## `std::pmr`

**Polymorphic memory resources** make it a run-time choice:

```cpp
alignas(16) std::byte buffer[4096];
std::pmr::monotonic_buffer_resource arena(buffer, sizeof buffer,
                                          std::pmr::null_memory_resource());
std::pmr::vector<int> v(&arena);   // uses the stack buffer
```

`monotonic_buffer_resource` is a bump arena. When the buffer runs out, it asks its **upstream**, the heap by default. With `null_memory_resource` it throws `std::bad_alloc` instead, which proves that a path never reaches the heap.

Watch out for growth. A vector growing through 1, 2, 4 and 8 `int`s leaves the old arrays behind, using 60 bytes instead of 32. Call `reserve` first.

## Common mistakes

- **Raw storage without `alignas(T)`.**
- **Checking `cursor + size <= end`.** The addition can overflow. Compare the size with the space left.
- **Resetting an arena that holds objects with destructors.** Whatever else they own leaks.
- **An arena that dies before the containers using it.**
- **Assuming preallocated memory is ready.** Write to every page at start-up.

## In an interview

Before writing a pool or arena, ask: one size or many? Are objects freed one by one? How many threads? What happens when it's full?

Worth saying: "`malloc` has a good average and a bad tail. If I know the size or the lifetime, I can use a free list or a pointer bump, and make the cost predictable."
