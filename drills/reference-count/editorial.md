**The increment is relaxed.** The caller already has a reference, so the object is alive and can't go away. Nothing is published by adding one.

**The decrement is `acq_rel`.** The release half says "I've finished with the object". The acquire half lets the last owner see all of those. Without it, the destructor could race with another thread's final write.

**Decide from the return value.** `fetch_sub` returns the value *before* the subtraction, so the last owner sees 1. Decrementing and then loading the count separately is a bug: two threads can both load 0, and both destroy the object.

Some libraries use a release decrement, and an acquire fence only when the count hits zero. That saves a little on ARM, because only the last owner needs the acquire. On x86-64, every version is the same `lock xadd` or similar.

**Say it aloud:** "Increment relaxed, decrement acquire-release. The last owner has to synchronise with every earlier release before it runs the destructor."
