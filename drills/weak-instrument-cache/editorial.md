A map of `shared_ptr` would own every instrument for ever. A map of `weak_ptr` only watches.

`lock()` is the important call. It checks that the object is alive **and** takes a reference in one atomic step. The pattern `if (!w.expired()) use(*w.lock())` is a race: another thread can drop the last reference between the two calls.

Dead entries still take space in the map, which is why `purge` exists. If the objects came from `make_shared`, each dead entry also pins the whole block, because the object and the control block are one allocation. The destructor has run, but the memory isn't returned until the last `weak_ptr` goes.

**Say it aloud:** "The cache holds weak references, so it can find the object but never decides its lifetime."
