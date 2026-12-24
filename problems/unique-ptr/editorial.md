## Approach

As with any owning type, `release` and `reset` do the real work and the rest is built on them. The interesting parts are the deleter, the converting constructor and the order of operations.

## Details that matter

**Reset order.** Deleting an object runs arbitrary code. That code may reach back to the pointer that owned it, for example when a parent and child refer to each other. If the old pointer is still stored, the destructor can see it or delete it a second time. So store first, then delete. The standard specifies the same order.

**Deleter in move assignment.** The old object must be destroyed by the deleter it came with, so call `reset` before assigning the new deleter. Doing it the other way round could return an object to the wrong pool.

**Empty deleter.** An ordinary member takes at least 1 byte even if its class is empty, and here padding turns that into 8. `[[no_unique_address]]` lets the empty member share the pointer's address. The older technique is to inherit from the deleter (the empty base optimisation), but you can't inherit from a `final` class or a function pointer, so a library needs a fallback for those.

**Converting constructor.** Without the `requires` clause, `std::is_constructible_v` would say that any `UniquePtr` converts to any other, and overload resolution could pick the constructor and then fail inside its body. It also doesn't replace the move constructor. A template is never one, so if you deleted the copy constructor and wrote only the template, moves between identical types would pick the deleted copy and fail to compile.

**Base class destructors.** Converting `UniquePtr<Derived>` to `UniquePtr<Base>` means `delete` runs on a `Base*`. That's undefined behaviour unless `Base` has a virtual destructor.

## Is it free?

In size, yes. In function calls, not quite. The Itanium C++ ABI, used on Linux, passes a class with a non-trivial destructor by address, so a `unique_ptr` argument goes through memory where a raw pointer would use a register. It rarely matters, and the cost goes away when the call is inlined.

## Follow-up questions

- Why must the moves be `noexcept`? `std::vector` and other generic code check for it, and moving a pointer has no reason to throw.
- Why prefer `make_unique` to `new`? It keeps `new` and the owner together, so nothing can leak between them, and you don't repeat the type.
- How would you support `T[]`? Add a partial specialisation with `operator[]` and `delete[]`, and no conversion from arrays of derived objects.
- What does a function pointer deleter cost? 8 bytes per pointer, and an indirect call unless the compiler can see the target. A small function object avoids both.
- When would you use `shared_ptr` instead? Only when no single owner exists. Its reference counts are atomic, so the cache line that holds them moves between cores when several threads copy it.
