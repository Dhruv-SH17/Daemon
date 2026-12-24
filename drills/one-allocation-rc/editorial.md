One struct holds the count and the value, so one `new` creates both. They also sit on the same cache line for small objects, so reading the object after touching the count is cheap.

`new Block(...)` handles two details for you. It frees the memory if the constructor throws, and since C++17 it respects over-alignment.

The real `std::shared_ptr` needs more: two atomic counts, a deleter chosen at run time, and support for `shared_ptr<Base>` pointing into a `Derived`. That's why it stores two pointers and its control block has virtual functions. You'll build that in [SharedPtr and WeakPtr](/problems/shared-ptr).

**Say it aloud:** "One allocation instead of two, and better locality. The cost is that a `weak_ptr` keeps the object's memory allocated after it has been destroyed."
