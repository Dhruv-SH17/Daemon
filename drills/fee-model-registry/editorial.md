Two patterns, each with one job:

- **Strategy:** code that charges fees depends on `FeeModel`, and doesn't know which one it has.
- **Factory:** one place turns a name from a config file into an object.

Storing a **maker** rather than a model matters, because each strategy may want its own rate. A shared model would have to be copied or locked.

Adding a venue is now a new class and one `add` call. Nothing that already works is edited, which is what the open-closed principle asks for.

It isn't free. A `switch` with two cases is shorter, and shows everything in one place. The registry earns its keep when models come from config, live in different modules, or are added often. On a hot path, a `std::variant` or a template avoids the virtual call.

**Say it aloud:** "I'd start with a `switch`, and move to a registry when the third or fourth case arrives, or when another team needs to add one."
