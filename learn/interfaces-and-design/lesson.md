Design is about what happens when the code has to change. A good split means that a new venue is one new file. A bad one means that it's an edit in eleven places, one of which you'll miss. Design questions come up in practical rounds, in code review and in "tell me about a system you built".

## Cohesion and coupling

Two old words cover most of it:

- **Cohesion** is how well the things in one place belong together. A class that parses messages, prices options and sends emails has very little.
- **Coupling** is how much one piece has to know about another. Two classes that share a global variable are tightly coupled.

You want high cohesion and low coupling. A quick test is to imagine a likely change, such as "the fee depends on the client", and count the files that you'd have to edit.

A module's **interface** is everything that a caller must know to use it. The best modules do a lot behind a small interface. `std::vector` hides allocation, growth and exception safety behind `push_back`. A class with twenty getters and setters hides nothing.

## Make wrong use hard

An interface should be difficult to use wrongly:

```cpp
send(100, 50, true, false);                            // which is the price?
send({.qty = 100, .price = 50, .hidden = true});       // clear
```

- Use an `enum class` instead of a `bool` argument.
- Give prices and quantities different types, so that swapping them doesn't compile.
- If two calls must always happen together, make them one call, or let a destructor do the second. That's [RAII](/learn/object-lifetime).
- Return `std::optional` for "there may be none", instead of a special value such as -1.

## SOLID, in one line each

People still ask about these five principles by name:

| Letter | Principle | In practice |
|---|---|---|
| S | Single responsibility | One reason to change for each class |
| O | Open-closed | Add behaviour with new code, without editing what works |
| L | Liskov substitution | A derived class must honour everything that callers expect of the base |
| I | Interface segregation | Several small interfaces, not one that nobody needs all of |
| D | Dependency inversion | Important code depends on an interface, not on the details |

Liskov is the one that gets tested. Suppose that `Gateway::send` promises not to block, and a `RetryingGateway` sleeps for a second inside it. It compiles and it's a `Gateway`, but every caller that relied on the promise is now broken. Inheritance is a promise about behaviour, not only about function names.

These are guides, not laws. Five classes and three interfaces for forty lines of logic is worse than forty lines.

## Four patterns worth knowing

A **design pattern** is a name for a common arrangement. The names are useful because they shorten a conversation.

**Strategy:** choose an algorithm at run time, behind one interface.

```cpp
struct FeeModel {
    virtual ~FeeModel() = default;
    virtual std::int64_t fee(std::int64_t qty, std::int64_t price) const = 0;
};
```

Often a `std::function` is enough. If the choice is known at compile time, use a template parameter. *Skip it* when there's one algorithm and no second in sight.

**Observer:** a publisher calls whoever has subscribed, without knowing who they are. Book updates that go to a strategy, a logger and a risk check are a natural fit. Watch for two things: a subscriber that's destroyed while it's still on the list, and a callback that changes the list while you're looping over it. *Skip it* when there's exactly one listener, since a direct call is easier to follow and to debug.

**Factory:** one place turns a description, such as a name from a config file, into an object. The rest of the code sees only the interface. *Skip it* when the caller knows the type, and could write `std::make_unique<Nasdaq>()`.

**Adapter:** wraps an interface that you're stuck with so that it looks like the one you want. A vendor's `double` prices and `char` sides become your ticks and enums at the edge, and spread no further. This one is nearly always worth it at the border with someone else's code.

## Inheritance or composition

**Composition** means having a part, and inheritance means being a kind of something. Prefer composition. A deep class tree fixes your choices early, and a change to the base reaches every class below it.

```cpp
class Session {
    Clock& clock_;      // has a clock
    Link& link_;        // has a link
    RateLimit limit_;   // has a rate limit
};
```

A good use of inheritance in C++ is one level deep: an abstract class with no data, and classes that implement it. Give the base a virtual destructor if anyone deletes objects through it.

In low-latency code, weigh up the cost of indirection too. A virtual call that's predicted costs a nanosecond or two, but it also stops inlining. [Virtual calls and static dispatch](/learn/dispatch-costs) has the details. Keep interfaces at the edges, and plain functions on data in the middle.

## Errors are part of the interface

Decide how each function reports failure, and say so:

- **Exceptions** for what the caller can't usually handle on the spot. In common implementations, they cost almost nothing when not thrown, and a microsecond or more when thrown.
- **A return value**, such as `std::optional` or [`std::expected`](/learn/expected-and-error-handling) in C++23, for outcomes that are part of normal work, like a rejected order.
- **An assertion** for a bug in the program itself.

Mixing them for the same kind of failure is what hurts, since callers then have to check both.

## When to add an abstraction

Wait until you have two or three real cases. A single case can't show you what varies. An interface that's guessed too early fits the first case, fights the second, and is hard to remove. A little repeated code is cheaper than the wrong abstraction.

There's one good reason to do it with a single real implementation: a test needs a second. That's why clocks and gateways get interfaces early.

## Common mistakes

- **Starting from patterns** and looking for somewhere to put them.
- **An interface for every class.** Most have one implementation, and always will.
- **A `Manager` or `Utils` class** that collects whatever has no home.
- **Leaking details**, such as returning a reference to an internal vector. Callers then depend on it being a vector.

## In an interview

Start from the change, not the pattern: "Venues get added often, so I'd put each one's fees behind a small interface. The matching logic rarely changes, so I'd keep that as plain functions." Then give the cost, before you're asked: "That's an extra virtual call for each fill, which is fine here." If you name a pattern, also be ready to say when you wouldn't use it.
