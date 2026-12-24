The header now mentions only `struct Impl;`. Adding a private member changes one `.cpp` file, and users only need to link again. The class's size never changes either, which keeps a shared library's binary interface stable.

The usual mistake is letting the compiler write the destructor in the header. `std::unique_ptr<Impl>` must be able to delete an `Impl`, and there it's incomplete. The error is "invalid application of 'sizeof' to incomplete type". Declare the destructor and moves in the class, and default them below, where `Impl` is known.

`unique_ptr` can't be copied, so the copy operations are yours to write. A `shared_ptr` would compile without any of this, but the copies would share state.

The cost is one allocation per object, an extra pointer to follow on each call, and calls that can't be inlined without link-time optimisation. That's fine for a configuration object, and wrong for something on the hot path.

**Say it aloud:** "Pimpl trades a run-time indirection for faster builds and a stable interface."
