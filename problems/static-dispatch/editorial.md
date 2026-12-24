## Approach

One concept does most of the work:

```cpp
template <class H, class M>
concept Handles = requires(H& h, const M& m) { h.on(m); };
```

It asks whether the expression compiles, and never evaluates it. `FeedHandler` combines two of these checks. `handles<M>` exposes the same check to callers, so the concept and the dispatcher can't disagree.

`std::visit` calls the generic lambda with the message's real type. `if constexpr` then discards the branch that doesn't apply. The condition depends on the template parameter `M`, so the discarded branch isn't instantiated and the missing overload isn't an error. A plain `if` would still have to compile both branches.

## Details that catch people out

- **`const` in the requires expression.** With `requires(H& h, M& m)`, a handler with `on(AddOrder&)` passes the concept, but `dispatch` can't call it.
- **A nearly right overload is silently ignored.** Optional functions have this cost. If someone writes `on(Trade&)`, or misspells `on_batch_end`, the code compiles and the event disappears. Exposing `handles<M>` lets the author write `static_assert(FeedDispatcher<MyHandler>::handles<Trade>)`.
- **Ignored return values.** The cast to `void` avoids a warning if `on` is `[[nodiscard]]`.

## Trade-offs

| | Virtual | Template |
|---|---|---|
| Handler chosen at run time | Yes | No |
| Inlining across the call | Only if devirtualised | Yes |
| Code size | One copy of the dispatcher | One copy per handler type |
| A missing function is reported | When the derived class is created | At the constraint |

The dispatcher still branches on the message type, because that is only known at run time. What it removes is the second, indirect step. The gain depends on how much inlining helps, so measure it. A well-predicted virtual call is cheap, and the difference may be small when the handler does real work.

## Follow-up questions

- **How does this compare with CRTP?** CRTP (a base class templated on its derived class) also resolves calls at compile time, but the handler must inherit from `Base<Derived>`. Concepts need no inheritance, and the constraint is written down where the compiler can check it.
- **When would you keep the virtual interface?** When the handler is chosen from configuration, comes from a plugin, or is called rarely.
- **Can the compiler devirtualise?** Yes, if it can prove the dynamic type, for example when the class is `final` or the object is created in view. You can't rely on it across translation units without link-time optimisation.
- **How would you support several handlers?** Hold a `std::tuple<Hs&...>` and use a fold expression to offer each message to every handler.
- **How would you insist that `on` is `noexcept`?** Add it to the requirement: `{ h.on(m) } noexcept;`.
