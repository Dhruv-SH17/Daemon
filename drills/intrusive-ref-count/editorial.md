The count lives in the object, so the pointer is 8 bytes instead of `shared_ptr`'s 16, and there's no second allocation. You can also rebuild an owner from a raw pointer safely, which matters when a C callback hands you a `void*`. The price is that every type must inherit from the base, and weak pointers are hard to add.

**Memory orders**

- `add_ref` is `relaxed`. The caller already holds a reference, so the object can't disappear.
- `drop_ref` is `acq_rel`. Each owner releases its writes, and the last one acquires them before `delete`. With `relaxed`, the destructor could run while another thread's write to the object isn't yet visible. That's a data race, and ThreadSanitizer reports it.

Taking the assignment parameter by value covers copy, move and self-assignment in one function. The new reference is taken before the old one is dropped.

**Say it aloud:** "Increment relaxed, decrement acquire-release, because the last owner has to see everyone else's writes before it destroys the object."
