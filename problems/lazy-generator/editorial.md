## Approach

There are three objects:

- **The promise** lives in the frame. It holds a pointer to the current value, and any exception.
- **The generator** owns the frame, through a handle. It's a `unique_ptr` in all but name.
- **The iterator** holds a copy of the handle. That's why a move doesn't disturb it: the frame stays where it is.

## Why a pointer is enough

`co_yield expr` is `co_await promise.yield_value(expr)`. A temporary in an expression lives until the end of the full expression, and the coroutine is paused in the middle of it. So the temporary is in the frame and still alive until the next `resume`. Storing a pointer makes a yield free, whatever the type.

## Where people go wrong

- **`final_suspend` returns `suspend_never`.** The frame frees itself at the end, and the next `done()` reads freed memory.
- **The exception is only checked in `begin`.** A failure in the middle then looks like a normal end, and the caller uses half the data.
- **`destroy` only when done.** A `break` out of the loop leaks the frame, and everything in it.

A move assignment is needed too, because `std::views` only accepts a temporary range that is fully movable. Swapping the handles is enough.

## Complexity

Each step is one resume and one pause, a few nanoseconds. There's one allocation, for the frame. The compiler may remove even that if it can see the generator's whole life, but don't count on it: check, as with any optimisation.

## Follow-up questions

- **How would you yield everything from another generator?** Loop over it and yield each item. For a tree, that costs one resume per level for each item. `std::generator` solves it with `elements_of`, which keeps a stack of handles and resumes the innermost directly.
- **Would you use it on the hot path?** Usually not. The resume is an indirect call that's hard to inline, and the frame may be allocated. It suits replay tools, parsers and tests.
- **How would you avoid the allocation?** Give the promise its own `operator new`, which takes frames from a pool.
- **Why can't it be copied?** The frame holds half-run local variables, and there's no way to copy those.
