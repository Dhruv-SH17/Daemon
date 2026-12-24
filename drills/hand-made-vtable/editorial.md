`p->table->value(p, spot)` is the whole cost of a virtual call written out: load the table pointer from the object, load the function pointer from the table, then make an indirect call. If the CPU predicts the target, that's a few cycles. The bigger loss is that the compiler can't see the function, so it can't inline it.

- **One pointer per object, one table per class.** This is why adding a second virtual function doesn't make objects any larger.
- **`destroy` is in the table** because only the real class knows what to delete. A `virtual` destructor is the same thing. Deleting through a base pointer without one is undefined behaviour.

Libraries use hand-made tables for type erasure, as in `std::function`. You'll need one for [Move-Only Function Without Allocation](/problems/inplace-function).

**Say it aloud:** "A virtual call is two loads and an indirect call. The real cost is usually the inlining it prevents, or a mispredicted target."
