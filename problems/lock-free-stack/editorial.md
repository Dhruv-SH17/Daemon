## Approach

There are two Treiber stacks over one array of nodes: the items, and the free nodes. A push takes a node from the free stack, fills it in, and pushes it onto the item stack. A pop does the reverse. Between the two steps, the node belongs to one thread alone, so the value itself needn't be atomic.

The head packs `{tag, index}` into 64 bits, and every successful CAS adds 1 to the tag.

## How ABA breaks the untagged version

The stack is A, B, C.

1. Thread 1 starts a pop. It reads head = A and next = B, then is paused.
2. Thread 2 pops A, pops B, and pushes A back. The stack is now A, C. Thread 2 still owns B.
3. Thread 1 resumes. Its CAS expects A, and the head is A, so it succeeds and sets the head to B.

B is now both owned by thread 2 and on top of the stack, and C is lost. With a tag, the head has changed three times by step 3, so the CAS fails and thread 1 tries again.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| CAS in push, on success | release | Publishes the node's value and `next` |
| Load of the head in pop, and a failed CAS | acquire | The thread is about to read the node's `next` |
| CAS in pop, on success | acquire | The thread is about to read the node's value |
| `next` | relaxed atomic | The head's release and acquire order it |

Three points deserve care:

- **`next` must be atomic.** A slow pop can read the `next` of a node that another thread has already taken and is linking into a list. The value it gets is useless, and the CAS will reject it. But with a plain integer, the read itself would be a data race.
- **The CAS in pop can be a plain acquire.** A pop also changes the head, and the next thread to pop reads that change. Does it still see the value of the deeper node, which someone else pushed? Yes. All changes to the head are read-modify-writes, and these continue the *release sequence* of every earlier push. An acquire therefore synchronises with all of those pushes.
- **Both directions matter.** The release that pushes a node onto the free stack ensures that its next owner can't overwrite the value while the previous reader is still copying it.

ThreadSanitizer reports each of these mistakes, and we checked them repeatedly.

## Is the tag enough?

A 32-bit tag wraps after about 4 billion changes. A thread would have to be paused for an exact multiple of that number, and resume with the same index on top. At 50 million changes per second, a wrap takes about 86 seconds, so this is very unlikely but not impossible. Using 16 bits for the index leaves 48 for the tag, and moves the wrap to about two months.

## Complexity

Each operation is O(1) plus retries. This is lock-free in the strict sense: a CAS fails only because another thread changed the head, or occasionally for no reason on some architectures. A paused thread never blocks the others, though it may hold on to one node.

It doesn't scale, though. Every operation fights over two cache lines. Real allocators add a small cache for each thread, and touch the shared list only for batches.

## Follow-up questions

- **Why use a fixed pool instead of `new` and `delete`?** With `delete`, a slow pop could read the `next` of a freed node, which is a use after free. A tag doesn't prevent that. A pool keeps the memory valid for ever.
- **How would you do it with dynamic nodes?** Use a safe reclamation scheme, such as hazard pointers or epoch-based reclamation. A node is then freed only when no thread can still be reading it.
- **Can you tag a real pointer?** Yes. Use a 128-bit CAS (`cmpxchg16b` on x86-64) to store a pointer and a 64-bit tag. Another option is to hide a small tag in unused pointer bits.
- **Does ABA happen on ARM with load-linked and store-conditional instructions?** Used directly, no: the store fails if the line was written, even with the same value. But C++ gives you only a CAS, which compares values, so portable code still needs the tag.
- **How would you pop everything at once?** Exchange the head for an empty one. You then own the whole list, and ABA isn't a concern for that operation.
