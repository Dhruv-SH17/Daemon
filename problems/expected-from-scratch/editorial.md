## Approach

A union gives space for either object without building one. From then on, every constructor, destructor and assignment is your job, guided by the flag `ok_`.

Construction and destruction are two cases each. Assignment has four:

| Left | Right | What to do |
|---|---|---|
| value | value | `T`'s own assignment |
| error | error | `E`'s own assignment |
| value | error | Destroy the value, then build the error |
| error | value | The hard one |

## The hard case

Destroy the error, build the value. If building it throws, the object holds **neither**, but its flag says there's an error. The destructor then destroys something that isn't there.

The answer is to keep a way back. Move the error out first, which can't throw. Then try. If it fails, move the error back in and rethrow.

`std::expected` does the same, and picks a direction from the types: it needs `T` or `E` to be nothrow move constructible, or assignment isn't available.

Copy assignment between different kinds makes a full copy first, while the left side is untouched, then moves from it. So only the move needs care.

## Complexity

Everything is O(1), plus the cost of the types' own operations. The size is the larger of the two, plus a flag and its padding: 8 bytes for an `int` and an `enum`.

## Follow-up questions

- **Why is `Expected(T)` implicit, but an error needs `Unexpected`?** Success is the common case, and `T` and `E` may be the same type. The wrapper makes an error visible in the code.
- **What does it cost next to an exception?** A test and a branch at each level when it succeeds, against nothing. On failure it's nanoseconds, against microseconds.
- **How would you make it trivially copyable for simple types?** Give the special functions two versions with `requires`, one of them `= default`. Then it can be returned in registers. This version can't be, because its copy constructor isn't trivial.
- **What stops a caller ignoring the result?** `[[nodiscard]]` on the class.
