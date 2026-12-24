`FeedHandler<Volume>` knows that it's the base of a `Volume`, so `static_cast<Derived&>(*this)` is valid and free. The call is then an ordinary member call that the compiler can inline.

Three things go wrong:

- **Calling `on_trade(m)` directly.** Without the cast, name lookup finds the base's own empty hook.
- **`static_cast<Derived>(*this)`**, without the `&`, tries to build a new object. If that compiles, the hooks change a temporary.
- **A misspelt hook.** There's no `override` to check it, so `on_trades` would silently never be called. That's the main weakness of CRTP with defaults, and one reason to prefer concepts in new code.

`struct B : FeedHandler<A>` also compiles by accident, and then the cast is undefined behaviour. The private constructor and `friend Derived` turn that into a compile error.

**Say it aloud:** "CRTP gives me the reuse of a base class with calls resolved at compile time. The cost is that there's no common base type, so I can't store different handlers in one container."
