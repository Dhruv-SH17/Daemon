Within one source file, globals are initialised from top to bottom. Between files, the order isn't specified. This is the **static initialisation order fiasco**. It's nasty because the order can change when you rename a file or upgrade the linker.

A `static` inside a function is built when control first reaches it, and C++11 made that thread-safe. After the first call, the cost is one check of a guard flag.

Another good answer is a table that needs no constructor at all: `constinit std::array<HandlerFn, 256>`. It's filled in before any code runs, and lookups are a single load.

`inline` matters because the header is included in many files. Without it, each file defines the functions again and the link fails with "multiple definition". With `static` instead, each file would get its own map, and registrations would vanish.

**Say it aloud:** "I'd avoid non-trivial globals. If I need one, I use a function-local static or `constinit`."
