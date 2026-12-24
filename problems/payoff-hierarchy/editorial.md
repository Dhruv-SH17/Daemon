## Approach

`PayoffValue` holds a `std::unique_ptr<Payoff>`. It only knows the base class, so it can't call a copy constructor directly. Instead, each concrete class implements `clone()`, which is a virtual copy constructor:

```cpp
std::unique_ptr<Payoff> clone() const override { return std::make_unique<Call>(*this); }
```

`Spread` stores its legs as two `PayoffValue` members. The compiler-generated copy constructor and destructor are then correct. This is the rule of zero: put ownership in one small class, and let everything else use the defaults.

## Details that matter

- **Virtual destructor.** Without one, deleting a `Call` through a `Payoff*` is undefined behaviour. In practice the derived destructor usually doesn't run, so anything the object owns leaks.
- **Protected copy operations.** With a public `operator=`, `base_ref = other_ref` compiles and copies only the base part. Making it protected turns the mistake into a compile error, while derived classes can still copy themselves.
- **Copy assignment.** `payoff_ = other.payoff_->clone()` builds the new object first, and only then frees the old one. That order handles both self-assignment and a throwing `clone()`. Calling `payoff_.reset()` first would break both.
- **`noexcept` moves.** `std::vector` moves its elements when it grows only if the move constructor can't throw, or if the type can't be copied. Otherwise it copies them, which here means a clone for each element.

## Trade-offs

| Option | For | Against |
|---|---|---|
| `clone()` with `unique_ptr` | Clear ownership, open to new types | One allocation per copy, one virtual call per evaluation |
| `shared_ptr<const Payoff>` | Copies don't allocate | Atomic reference counts, and it's only safe if payoffs never change |
| `std::variant<Call, Put, ...>` | No allocation, and calls can be inlined | The list of types is fixed at compile time |
| Template on the payoff type | Fastest, as the compiler sees the whole loop | The payoff can't be chosen at run time |

## Complexity

Evaluating a payoff costs one virtual call per node. A copy costs one allocation per node. A `Spread` with simple legs has three nodes.

## Follow-up questions

- **Why does `clone()` return `unique_ptr<Payoff>` in every class, and not `unique_ptr<Call>` in `Call`?** Covariant return types only work for raw pointers and references. `unique_ptr<Call>` converts to `unique_ptr<Payoff>`, but it isn't covariant with it.
- **How could you avoid writing `clone()` in every class?** Use the curiously recurring template pattern (CRTP): a `Cloneable<Derived>` base that implements `clone()` with `static_cast<const Derived&>(*this)`.
- **Is the virtual call a problem in a Monte Carlo pricer?** The call itself is usually predicted well, but it stops the compiler from inlining and vectorising the loop. A common fix is to make the virtual function take a whole array of spots.
- **How would you avoid the allocation?** Give `PayoffValue` a small inline buffer and construct small payoffs inside it, as `std::function` does for small callables.
- **What if someone adds a class derived from `Call` and forgets `clone()`?** It inherits `Call::clone()`, so its copies are sliced to a plain `Call`. Marking leaf classes `final` prevents it.
