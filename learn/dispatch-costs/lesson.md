**Dispatch** means choosing which function to run. If the compiler can choose, the call is cheap or disappears. If the choice waits until run time, it costs a few cycles, and sometimes many more. You need to know the mechanism, and when it matters.

## How a virtual call works

A class with a virtual function has a **vtable**: a constant table of function pointers, one per class. Each object starts with a hidden pointer to it, the **vptr**.

```
Call object                   vtable for Call
[ vptr | strike ] ──────────► [ &Call::value | &Call::~Call ]
```

(On Linux the table also holds type information for `dynamic_cast`, and two versions of the destructor.)

`payoff->value(spot)` becomes two loads and an indirect call: load the vptr from the object, load the function's address from the table, call it. The first virtual function adds 8 bytes to each object. More of them add nothing per object. A class with several polymorphic bases has a vptr for each.

## What it costs

- **Predicted and in cache:** a few cycles more than an ordinary call.
- **Mispredicted:** roughly 15 to 20 cycles more. Mixed types in random order defeat the predictor.
- **Cache misses:** a `vector<unique_ptr<Base>>` scatters its objects around the heap.
- **No inlining:** often the largest cost. The compiler can't simplify or vectorise across the call.

Grouping the objects by type before the loop fixes the prediction without a redesign.

## Construction and destruction

While a base constructor runs, the object **is** a base object, and the vptr points at the base's table. So a virtual call there reaches the base's version. Destructors are the same. It's also why a base constructor mustn't start a thread that calls a virtual function.

Deleting a derived object through a base pointer is undefined behaviour unless the base's destructor is `virtual`. Copying a `Derived` into a `Base` **slices** it: only the base part is copied.

## Static dispatch

If the compiler knows the real type, it can call directly and inline. Marking a class `final` helps: a call through a reference to it needs no lookup.

**Templates** go further. Each handler type gets its own copy of the code. The costs are longer builds, more machine code and implementations in headers.

**CRTP**, the curiously recurring template pattern, gives a base class the derived type as a parameter, so it can call down without a vtable:

```cpp
template <class Derived>
struct Handler {
    void process(const Msg& m) {
        static_cast<Derived*>(this)->on_trade(m);   // resolved at compile time
    }
    void on_trade(const Msg&) {}                    // default
};
struct Vwap : Handler<Vwap> { void on_trade(const Msg& m); };
```

The danger is a misspelt hook: the default silently runs. If the casting function has the same name as the hook, and the derived class doesn't define it, it calls itself for ever. In C++20, concepts often do the job more clearly.

**`std::variant`** suits a closed set of types in one container. The values are stored inline, and `std::visit` picks the function from the index. It avoids the pointer chase, but the branch can still be mispredicted.

## Type erasure

`std::function` holds any callable, using what is really a hand-made vtable. In libstdc++, a small trivially copyable capture of up to 16 bytes is stored inside, and anything else goes on the heap. If you only call it during the current function, a two-pointer `function_ref` is enough and never allocates.

## Empty classes

An empty class has size 1, so an empty **member** often costs more after padding. An empty **base** usually costs nothing. This is the empty base optimisation. `[[no_unique_address]]` does the same for members.

## Common mistakes

- **Calling virtual functions slow without saying why.** Name the cost: inlining, prediction or cache misses.
- **Forgetting the virtual destructor.**
- **Slicing** by taking a base class by value.

## In an interview

Draw the object, the vptr and the table. Then talk about cost, starting with inlining.

Worth saying: "The two loads are cheap. What I lose is inlining, and if the types are mixed, I pay for mispredicted branches. If the type is fixed at start-up, I'd make it a template parameter."
