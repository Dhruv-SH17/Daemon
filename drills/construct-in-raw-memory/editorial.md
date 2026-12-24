Allocating memory and creating an object are separate steps. `::new (address) T(args)` does only the second, and `p->~T()` ends the lifetime without freeing anything.

Writing `*out = *first` is the classic mistake. For a `std::string`, the assignment operator would read the garbage at `out` as a pointer and a length.

The rollback works because `next` always marks the end of the finished copies. If a constructor throws, that slot never became an object, so it must not be destroyed.

`std::uninitialized_copy` and `std::destroy` do exactly this. You'll use the same pattern in [Vector with the Strong Exception Guarantee](/problems/vector-exception-safety).

**Say it aloud:** "Assignment needs a living object on the left. In raw memory I have to construct."
