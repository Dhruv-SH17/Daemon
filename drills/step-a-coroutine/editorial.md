Each promise function answers one question:

- **`initial_suspend`:** run now, or wait? `suspend_always` waits for the first `step`.
- **`final_suspend`:** free the frame at the end, or keep it? The `Stepper` still calls `done()` and `destroy()`, so the frame has to stay. With `suspend_never`, both read freed memory.
- **`unhandled_exception`:** what about a throw? It's called inside a `catch`, so it can keep `std::current_exception()`, and `step` rethrows it.

The class is then an ordinary owner of a resource, like `unique_ptr`. `destroy()` on a paused coroutine runs the destructors of its live local variables.

**Say it aloud:** "Pause at the end so that the owner can look at the result, and let the owner destroy the frame."
