"Undefined reference", "multiple definition", and a program that behaves differently after an unrelated change all come from the same place: the compiler sees one file at a time. That limit also decides what can be inlined.

## The steps

1. **Preprocess:** paste in every `#include`. The result is a **translation unit**.
2. **Compile:** turn each unit into an object file, `.o`. It lists the **symbols** it defines and those it needs.
3. **Link:** match needs to definitions, and write the program.

A **declaration** says that something exists: `int next_id();`. A **definition** provides it. The compiler is satisfied with a declaration, and the linker needs exactly one definition. Hence the two classic errors:

- **Undefined reference:** declared and used, but no object file defines it.
- **Multiple definition:** several object files do, often because a function was defined in a header.

`nm -C file.o` lists the symbols. `U` means needed, `T` means defined.

## The one definition rule

The **ODR** says that an ordinary function or variable has one definition in the whole program. Some things may be defined in several units, as long as the definitions are **identical**: classes, templates and `inline` functions or variables. The linker keeps one copy.

So `inline` today really means "may be defined in many files". It isn't a command to inline. Functions defined inside a class, and `constexpr` functions, are `inline` already. A `static` function, or one in an unnamed namespace, is private to its file.

If two files have different versions of the same `inline` function or class, that's an **ODR violation**. The program is broken, and usually nobody tells you. The linker picks one version for everybody. Common causes are a macro that changes a struct in some files only, and two helper structs with the same name in different `.cpp` files. Put file-local helpers in an unnamed namespace.

## Initialisation order

Within one file, globals are initialised from top to bottom. Between files, the order is unspecified. If one global's constructor uses another from a different file, it may see an object that hasn't been built. That's the **static initialisation order fiasco**. Use a `static` inside a function, which is built on first use, or `constinit`.

## Inlining

**Inlining** replaces a call with the function's body. Saving the call matters less than what follows: constants propagate, checks vanish, and loops can vectorise. The compiler can only do it if it can see the body.

A function defined in another `.cpp` file is invisible, so the call stays. You can define it in the header, or use **link-time optimisation** (LTO). With `-flto`, object files keep the compiler's internal form, and optimisation runs across the whole program at link time. It can then inline between files and devirtualise more calls. Builds take longer.

**Profile-guided optimisation** builds once with `-fprofile-generate`, runs a typical workload, then rebuilds with `-fprofile-use`. The compiler then knows which branches and calls are hot. The profile must look like production.

Inlining everything isn't good either: bigger code can miss the instruction cache. `[[gnu::noinline]]` keeps rare error handling out of the hot path.

## Faster builds

- **Forward declare** a class instead of including its header, if you only use pointers or references to it.
- **`extern template class Parser<Itch>;`** in the header, with `template class Parser<Itch>;` in one source file, stops every file from instantiating it again.
- **Pimpl:** keep the private members in a struct defined in the `.cpp`, behind a `unique_ptr`. Changing them no longer rebuilds the users. It costs an allocation and an indirection, so keep it off the hot path. The destructor must be defined where the struct is complete.

## A layout detail

In the Linux ABI, a derived class can put its members in a base's unused tail padding, but not if the base is a plain C-like type. Adding an empty constructor can therefore change a derived class's size. Code built with different ideas of a layout can't be linked safely.

## Common mistakes

- **Believing `inline` forces inlining.**
- **A non-`inline` function or variable defined in a header.**
- **`static` data in a header**, which gives each file its own copy.
- **Benchmarking without the production flags.**

## In an interview

Be ready to explain a linker error, and why a small function in another file isn't inlined.

Worth saying: "The compiler works on one translation unit at a time. To inline across files, it needs the body in a header, or LTO."
