## Approach

A free slot contains no object, so its bytes can hold a pointer to the next free slot. The pool then needs only one extra pointer, to the head of that list. `acquire` pops the head and `release` pushes onto it. Both are O(1), and last in, first out order comes for free.

A `union` of a link and `alignas(T) std::byte[sizeof(T)]` has the right size and alignment for either use, including a `T` smaller than a pointer.

## Object lifetimes

`acquire` starts a `T`'s lifetime with placement new. `release` ends it by calling the destructor, and then uses placement new again to create a `Slot` holding the link. Writing a pointer through a cast, without creating an object there, tends to work in practice, but the standard doesn't guarantee it.

## Where the bugs are

- **A constructor that throws.** The slot has to go back. It isn't enough to delay updating the head until the constructor succeeds: by then the constructor may have overwritten the link stored in the slot, so the head points to a slot with a corrupt link. Write the link again.
- **Nested calls.** If you construct before unlinking, a constructor that calls `acquire` gets the slot it is itself being built in. If you push before destroying, writing the link damages the object that is about to be destroyed.

## Trade-offs

| Design | Acquire | Extra memory | Notes |
|---|---|---|---|
| Intrusive list | O(1) | none, if `T` is at least 8 bytes | Reads the free slot, which is a cache miss if it has gone cold |
| Separate stack of free indices | O(1) | 4 bytes per slot | Never reads the slot itself |
| Bitmap | O(n / 64) | 1 bit per slot | Lets you iterate over live objects, and detects double release |

The constructor here touches every slot. That is often what you want, because it makes the kernel map the pages at start-up and not on the first order. If start-up time matters more, keep a "never used" index and link slots only when they are first released.

## Follow-up questions

- **How would you detect a double release?** In debug builds, keep a bitmap of live slots. You can also check that the pointer lies inside the array and on a slot boundary, or poison free slots with AddressSanitizer's manual poisoning macros.
- **What if objects are still live when the pool is destroyed?** The free list doesn't tell you which slots are in use, so you need a bitmap, or a walk of the list to mark the free ones. Asserting that `size()` is zero is a reasonable policy.
- **How would you make it thread-safe?** Give each thread its own pool if you can. A lock-free list shared by all threads needs protection from the ABA problem: a thread reads head A and its link B, and while it is paused others pop A, pop B and push A back. Its compare-and-swap then succeeds and installs B, which is in use. A version counter packed next to the head is the usual fix.
- **Why might you use 32-bit indices for the links?** They allow slots of 4 bytes, and stay valid if the pool is in shared memory mapped at different addresses.
