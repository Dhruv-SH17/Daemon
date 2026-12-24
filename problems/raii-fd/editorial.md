## Approach

Store one `int`, with -1 for "nothing". Build everything from two operations:

- `release` returns the value and stores -1.
- `reset` stores the new value, then closes the old one.

The destructor is `reset()`, the move constructor starts from `other.release()`, and move assignment is `reset(other.release())`. There's only one call to `::close` in the class, which makes "exactly once" easy to check.

## The traps

- **Zero is valid.** If a process closes standard input, the next `open` returns 0. A test such as `if (fd_)` or `fd_ > 0` leaks it.
- **Self-move.** `reset(other.release())` is safe without a special case. `release` empties the object, so `reset` sees nothing to close and stores the descriptor again.
- **Retrying on `EINTR`.** For `read` and `write` a retry is right. For `close` on Linux it isn't, because the descriptor is released early in the call, before the step that can be interrupted. By the time you retry, another thread may have been given the same number.
- **`noexcept` moves.** When a `std::vector` grows, it moves copyable elements only if their move can't throw. A move-only type is always moved, but without `noexcept` the vector loses its guarantee that a failed `push_back` changes nothing.

## Trade-offs

The destructor ignores errors from `close`, because it has no good way to report them. For a file, a failed `close` can be the first sign that data wasn't written. Code that cares should call `fsync` and check its result first.

Every operation is O(1), and the object is the size of an `int`.

## Follow-up questions

- Could you use `std::unique_ptr` with a custom deleter? Yes, but its deleter must define a `pointer` type that wraps an `int` and compares with `nullptr`. A small class is clearer.
- What if one thread closes a descriptor while another is reading from it? The number may be reused under the reader. This class doesn't fix that: stop the reader first.
- Why pass `O_CLOEXEC` to `open`? Without it, a child started with `fork` and `exec` inherits the descriptor, which keeps the file or socket open after you've closed it.
- What does the destructor do to `errno`? `close` may overwrite it. If callers read `errno` after a scope ends, save and restore it in `reset`.
