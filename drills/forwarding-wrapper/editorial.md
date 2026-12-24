Two tools do the work:

- `Args&&` is a **forwarding reference** because `Args` is deduced. For an lvalue `string`, `Args` becomes `string&`. For an rvalue, it's plain `string`. `std::forward<Args>` uses that to restore the original category.
- `decltype(auto)` returns exactly what the expression's type is, including the reference. Plain `auto` would return a copy of the `int`.

`return f(...)` is also allowed when `f` returns `void`, so no special case is needed. `std::invoke` additionally supports pointers to members, but `std::forward<F>(f)(...)` is a fine answer.

**Say it aloud:** "`std::move` always casts to an rvalue. `std::forward` casts to an rvalue only if the caller gave me one."
