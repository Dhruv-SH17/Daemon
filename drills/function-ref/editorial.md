This is **type erasure** in its smallest form. The constructor knows the real type `F`, and saves that knowledge in a function pointer. After that, nothing in `FunctionRef`'s own type mentions `F`.

The trap is the constructor template. For `FunctionRef b = a;` with a non-const `a`, `F&&` deduces `FunctionRef&`, an exact match. The copy constructor needs a `const` added, so the template wins, and `b` ends up pointing at `a`. When `a` changes or dies, `b` breaks. Any single-argument forwarding constructor needs this guard.

Compared with `std::function`: no allocation, no copy, trivially copyable, and small enough to pass in two registers. In exchange, it doesn't own the callable, so never store one beyond the call. C++26 adds `std::function_ref`.

**Say it aloud:** "The constructor captures the type in a function pointer, and the object pointer is a `void*`."
