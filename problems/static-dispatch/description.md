## Prerequisites

**What you should already know**

- Virtual functions, and what a vtable is
- Function templates and generic lambdas
- `std::variant` and `std::visit`

**What to study first**

- [Concepts and constraints](https://en.cppreference.com/w/cpp/language/constraints)
- [Requires expressions](https://en.cppreference.com/w/cpp/language/requires), for asking whether some code would compile
- [`if constexpr`](https://en.cppreference.com/w/cpp/language/if#Constexpr_if)
- The cost of virtual calls: the call itself is cheap, but it usually stops the compiler from inlining

## Task

A feed handler reports each market data message through an interface like this:

```cpp
struct IHandler {
    virtual void on(const AddOrder&) = 0;
    virtual void on(const CancelOrder&) = 0;
    virtual void on(const Trade&) {}
    virtual void on(const Heartbeat&) {}
    virtual void on_batch_end() {}
    virtual ~IHandler() = default;
};
```

The strategy's type is known when the program is built, so the virtual calls buy nothing. Replace the interface with compile-time dispatch.

```cpp
using Message = std::variant<AddOrder, CancelOrder, Trade, Heartbeat>;

template <class H>
concept FeedHandler = /* ... */;

template <FeedHandler H>
class FeedDispatcher {
public:
    explicit FeedDispatcher(H& handler);

    template <class M>
    static constexpr bool handles = /* ... */;

    bool dispatch(const Message& message);
    std::size_t dispatch_batch(std::span<const Message> messages);
};
```

The message structs are in the starter code. Don't change them.

## Requirements

**`FeedHandler<H>`** is satisfied when an lvalue of type `H` can be called as `h.on(m)` with a `const AddOrder` and with a `const CancelOrder`. Those two are mandatory. A handler doesn't inherit from anything.

**`handles<M>`** is `true` when an lvalue of type `H` can be called as `h.on(m)` with a `const M`. So `on(Trade&)` doesn't count, because it can't accept a `const` message.

**`dispatch`** calls the handler's `on` for the message's type.

- It returns `true` if the handler has a suitable `on`.
- Otherwise it does nothing and returns `false`. A missing `on(const Trade&)` or `on(const Heartbeat&)` must not be a compile error.
- `on` may return any type. The dispatcher ignores the value.

**`dispatch_batch`** dispatches each message in order and returns how many were handled. After the last message it calls `handler.on_batch_end()` once, if the handler has that function. This happens for an empty batch too.

## Constraints

- No `virtual`, `dynamic_cast` or `std::function`.
- The dispatcher refers to the caller's handler. It must not copy it, because a handler may not be copyable.
- `dispatch` and `dispatch_batch` don't allocate memory.
- A `Message` is never `valueless_by_exception`.

## Example

```cpp
struct CountAdds {
    int adds = 0;
    void on(const AddOrder&) { ++adds; }
    void on(const CancelOrder&) {}
};

CountAdds h;
FeedDispatcher d(h);
d.dispatch(AddOrder{1, 100, 10, 'B'});  // true, h.adds == 1
d.dispatch(Trade{1, 100, 5});           // false: CountAdds has no on(const Trade&)

FeedHandler<int>                        // false
```

## Why this matters

A virtual call loads the vtable pointer, loads the function address, then makes an indirect jump. The larger cost is usually that the compiler can't inline through it. When the handler's type is a template parameter, a small `on` can be inlined into the parsing loop, and an unhandled message type costs almost nothing.

Expect an interviewer to ask what you lose. Good answers include runtime flexibility, longer compile times and larger binaries. A test also compares your version's speed with the virtual one.
