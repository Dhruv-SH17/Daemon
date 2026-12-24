The bugs in the starter:

1. `new char[strlen(name)]` has no room for the terminator, so `strcpy` writes one byte past the end.
2. The loop in `find` uses `<=` and reads one slot too many.
3. `name` accepts `id == count_`.
4. The array is freed with `delete` instead of `delete[]`, both when growing and in the destructor.
5. The strings themselves are never freed.
6. The default copy shares every pointer, so two destructors free the same memory.

You could fix all six, and add a copy constructor and an assignment operator. It's better to make them impossible. A `std::deque<std::string>` never moves existing elements when you add at the end, so `c_str()` stays valid, and the compiler-generated copy is correct. A `std::vector<std::string>` would not do: short strings live inside the string object, which moves when the vector grows.

**Say it aloud:** "I'd rather delete the manual memory management than patch it, because then I don't need a destructor or copy operations at all."
