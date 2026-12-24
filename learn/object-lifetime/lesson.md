C++ has no garbage collector. Instead, it guarantees exactly when each object is destroyed. Many questions about leaks, crashes and exceptions come down to saying which objects are alive on a given line.

## Memory isn't an object

`new Order(5)` allocates memory, then runs the constructor. The object's **lifetime** begins when the constructor finishes. Containers do the two steps separately, so they can hold spare capacity with no objects in it:

```cpp
alignas(Order) std::byte raw[sizeof(Order)];   // memory, no object
Order* o = new (raw) Order(5);                 // "placement new": construct here
o->~Order();                                   // destroy, without freeing
```

Using the memory as an `Order` before or after that is undefined behaviour. That includes assigning to it, because `operator=` needs a living object. Since C++20 there's one exception: `int`, and plain structs of such types, come alive by themselves in memory from `malloc`. A `std::string` doesn't, even as a member of such a struct.

## Order

- **Locals** are destroyed in reverse order when their scope ends, whether by the closing brace, `return` or an exception.
- **Inside an object**, bases are built first, then members, then the constructor's body runs. Destruction is the reverse.
- **Members are built in the order they're declared**, whatever the initialiser list says:

```cpp
struct Ring {
    std::size_t mask;       // built first
    std::size_t capacity;   // built second
    Ring(std::size_t n) : capacity(n), mask(capacity - 1) {}   // mask reads garbage
};
```

- **A virtual base** is built once, by the most derived class. Arguments that intermediate classes pass to it are ignored.

## RAII

**RAII** (resource acquisition is initialisation) means giving each resource to an object whose destructor releases it. Cleanup then happens on every path, including the ones you forgot. `std::unique_ptr`, `std::vector` and `std::lock_guard` are all this one idea.

## When a constructor throws

If a constructor throws, the object never existed, so **its destructor doesn't run**. Members and bases that were already finished are destroyed.

```cpp
struct Session {
    Socket* a; Socket* b;
    Session() : a(new Socket), b(new Socket) {}   // if the second throws, a leaks
    ~Session() { delete a; delete b; }            // never runs in that case
};
```

With two `std::unique_ptr` members, `a` would be cleaned up. So give each resource its own owner. One twist: if a constructor delegates to another, the object counts as complete once the inner one finishes, and a later throw does run the destructor.

## Temporaries and references

A **temporary** dies at the end of the full expression, usually the semicolon. Binding it directly to a local `const&` or `&&` extends its life:

```cpp
const std::string& a = make_name();              // fine: extended
const std::string& b = std::max(x, make_name()); // dangles if the temporary is the larger one
std::string_view   c = make_name();              // dangles: a view isn't a reference
```

In lambdas, `[x]` copies `x` when the lambda is created, and `[&x]` refers to the original. Inside a member function, `[=]` copies the **`this` pointer**, not the object. Use `[*this]` to copy the object.

## Initialisation

- `int x;` in a function has no defined value. `int x{};` is 0. With an empty constructor that you wrote, `T() {}`, members stay uninitialised even after `T t{};`.
- Braces prefer a constructor taking `std::initializer_list`. `std::vector<int>{10, 0}` has two elements, and `(10, 0)` gives ten. Braces also refuse narrowing, such as `double` to `int`.

## Common mistakes

- **Assigning into raw memory** instead of constructing there.
- **Raw storage without `alignas`.** An array of `std::byte` only promises alignment 1.
- **A class that owns two raw resources.**
- **Returning a reference or view to a local.**

## In an interview

You may be asked to predict the output of a program that prints in constructors and destructors, or to find the leak in one that throws. Work aloud: bases, members in declaration order, body, then everything in reverse.

Worth saying: "If the constructor throws, the destructor doesn't run, but the destructors of the finished members do. That's why each resource gets its own owner."
