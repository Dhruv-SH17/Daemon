## Approach

The constructor is the only place that knows the callable's type `D`. Before it finishes, it has to save everything needed later:

- the callable itself, built in the buffer with placement new
- a pointer to a table with three functions compiled for `D`: call it, move it to another buffer, destroy it

Each function takes a `void*` and casts it back to `D*`. This is what the compiler generates for virtual functions. Writing it by hand lets the object keep value semantics, and puts the table pointer next to the buffer instead of inside it.

One `static constexpr` table per type means the object pays for a single pointer, however many operations there are. A null table pointer marks the empty state.

## Constraints

`std::is_constructible` looks only at declarations. A `static_assert` in the constructor body stops the build with an error, but the trait still says yes. A `requires` clause removes the constructor from overload resolution, so generic code can ask first.

The check that `D` isn't `InplaceFunction` matters for two reasons. A forwarding constructor is a better match than the deleted copy constructor for a non-const lvalue. Also, checking whether the class is move-constructible while choosing its own constructor would be circular.

## Moving

The type is unknown in the move constructor, so the table has to do it. `relocate` combines "move-construct there" with "destroy here", because the two always happen together, and one indirect call is cheaper than two. Copying the bytes instead would break any capture that points into itself, such as libstdc++'s short `std::string`.

The move is `noexcept` only because callables that may throw on a move are rejected. Otherwise a failed move would leave assignment with no callable in either object.

## Complexity

Construction, moving and destruction cost one constructor or destructor call, plus an indirect call. Calling costs a null check and an indirect call, about the same as a virtual function. The compiler usually can't inline through it, which often matters more than the call itself.

## Trade-offs

- **Table pointer, or function pointers in the object?** Storing `invoke` directly saves one memory load per call, and costs 8 more bytes per object. It's a common choice when calls greatly outnumber moves.
- **Fixed capacity.** Every object pays for the largest callable it might hold. In return, growing a capture past the limit is a compile error and not a silent allocation.

## Follow-up questions

- **When does `std::function` allocate?** In libstdc++, when the callable is larger than 16 bytes or isn't trivially copyable. The standard only encourages avoiding allocation for small callables.
- **Why does `std::function` need copyable callables?** It is copyable itself, and it can't know at compile time whether a copy will ever be made. C++23 adds `std::move_only_function`, which drops the requirement but may still allocate.
- **How could you remove the null check in `operator()`?** Point empty objects to a table whose `invoke` throws.
- **How would you support `R(Args...) const` or `noexcept`?** Add partial specialisations for those signatures. The `const` one calls the stored object through a `const D&`.
- **When is `function_ref` a better choice?** When the callable only has to live for the duration of a call. It stores one pointer to the callable and one to a function, and owns nothing.
