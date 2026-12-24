## Approach

A `SharedPtr` is two pointers: one to the object, and one to a **control block** that holds the counts and knows how to destroy the object. The block is a small class hierarchy:

- `PointerBlock<Y, D>` stores the original pointer and the deleter, for `SharedPtr(new Y)`.
- `InlineBlock<T>` stores the object itself, for `MakeShared`. It needs only one allocation, and the counts sit next to the object.

`SharedPtr<T>` sees only the base class, so neither the deleter nor the original type appears in its own type. That is type erasure, and it's why a non-virtual `~Base` does no harm here.

## Two counts

The object dies when the strong count reaches 0. The block has to live longer, because a `WeakPtr` must be able to read the count. Treat all the strong references together as owning one weak reference: the thread that takes the strong count to 0 destroys the object, then drops that weak reference. Whoever takes the weak count to 0 deletes the block. This leaves one clear rule for each count.

## Memory ordering

| Operation | Order | Why |
|---|---|---|
| Increment | relaxed | The caller already holds a reference, so nothing depends on the order |
| Decrement | acq_rel | Release publishes this owner's writes, and acquire lets the last owner see them before destroying the object |
| `lock()` compare-exchange | relaxed on success | It only has to be atomic. The object's contents reached this thread along with the `WeakPtr` |

If the decrement were relaxed, the destructor could run before another owner's last write became visible. A cheaper variant uses release for every decrement, and an acquire fence only when the count reaches 0. x86 gains nothing from it, and ThreadSanitizer doesn't understand fences.

## Why `lock()` needs a loop

"If the count isn't 0, increment it" is two steps. Between them the last owner can take the count to 0 and destroy the object. The increment then brings the count back to 1, and hands out a pointer to a dead object. `compare_exchange_weak` performs the increment only if the count is still the value that was checked.

## Assignment

Copy and swap takes the new reference before dropping the old one. That order handles self-assignment, and also `head = head->next`, where dropping the old head destroys the right-hand side.

## Complexity

Every operation is O(1) apart from `lock()`, whose loop retries only when another thread changed the count. An atomic increment costs a few nanoseconds uncontended. When several cores copy the same pointer it can cost over ten times as much, because the cache line moves between them.

## Follow-up questions

- **What is the drawback of `make_shared`?** The object's memory can't be freed until the last `WeakPtr` goes, because it shares an allocation with the block. It also can't use a custom deleter.
- **Is `shared_ptr` thread-safe?** The counts are. The pointer object itself isn't: two threads that read and write the same `shared_ptr` variable race. C++20 has `std::atomic<std::shared_ptr<T>>` for that. The object it points to gets no protection either.
- **How does `enable_shared_from_this` work?** The base class holds a `weak_ptr` to the object, which the first `shared_ptr` fills in. `shared_from_this` locks it.
- **What is the aliasing constructor?** It shares ownership of one object while pointing to another, usually a member. It's easy to add here, since the two pointers are already independent.
- **What can go wrong when a long list of `SharedPtr` nodes is destroyed?** Each node's destructor destroys the next, so the recursion can overflow the stack. Unlink the nodes in a loop.
- **How would you avoid the atomics on a hot path?** Pass a `const T&` or a raw pointer to code that doesn't share ownership, move instead of copying, or use `unique_ptr`.
