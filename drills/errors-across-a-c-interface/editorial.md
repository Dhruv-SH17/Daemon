An exception that reaches a caller built without C++ support can't be handled there, and usually ends the program. So a library stops them all at its edge, in one function that every entry point uses.

- **Order.** Handlers are tried from the top. `std::invalid_argument` is a `std::exception`, so it must come first.
- **`catch (...)`** is needed because anything can be thrown. Here the function is `noexcept`, so an exception that got past the handlers would call `std::terminate`.
- **Cutting text.** `strncpy` and `memcpy` leave no terminating zero when the text is cut. `snprintf` always writes one. Use `"%s"`, and never the message itself as the format.

**Say it aloud:** "Inside the library I can use exceptions. At the boundary, they become codes, in one place."
