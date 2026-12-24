## Lists

A template can't loop over a type list directly. Instead, a partial specialisation for `TypeList<Ts...>` names the pack, and a fold expression or a `constexpr` function works on it.

**`contains_v`** is one fold: `(std::is_same_v<Ts, T> || ...)`. A fold over `||` gives `false` for an empty pack, so the empty list needs no special case.

**`index_of_v`** uses the fact that `||` stops at the first `true`. Each type that doesn't match adds 1 to a counter, so the counter ends at the position of the first match.

**`remove_adjacent_duplicates_t`** is recursive pattern matching:

```cpp
// Two equal values in front: drop one.
template <auto V, auto... Rest>
struct Unique<ValueList<V, V, Rest...>> : Unique<ValueList<V, Rest...>> {};
// Two different values in front: keep the first.
template <auto V, auto W, auto... Rest>
struct Unique<ValueList<V, W, Rest...>> : Prepend<V, typename Unique<ValueList<W, Rest...>>::type> {};
```

`V, V, Rest...` matches both specialisations. The first is more specialised, so the compiler picks it.

## The dispatcher

There are two tables, both built by the compiler:

1. `type_table` maps a code to a position. A `constexpr` function fills it with ordinary assignments.
2. An array of function pointers, one per message type, all with the same signature. Each function is an instance of `decode_and_call<Msg, Handler>`.

A packet then costs two loads and an indirect call, however many message types there are.

- **Alignment.** The message starts one byte into the packet, so casting the pointer to `const Msg*` is undefined behaviour. `memcpy` into a local is safe, and compilers turn a small fixed-size copy into plain loads.
- **Length first.** Check the size before copying. Never trust the length of anything from a network.
- **Handler type.** For an lvalue argument, `Handler&&` deduces `Handler` as a reference type. The solution removes the reference, but keeps `const`.

## Trade-offs

| Dispatch method | For | Against |
|---|---|---|
| Function pointer table | Same cost for any number of types | The compiler can't inline the handler through the pointer |
| `switch` on the code | Handlers can be inlined | Each message needs a hand-written case |
| Fold: `((code == Ms::kType && call<Ms>()) || ...)` | Generated and inlinable | May compile to a chain of comparisons, so list common messages first |

The two loads could be one if the table held 256 function pointers. That takes 2 KiB, against 256 bytes for the positions plus 8 bytes per message.

## Complexity

At run time, `dispatch` takes O(1), plus the copy. At compile time, `Unique` creates a new list type for each value, so a list of `n` values costs O(n^2) in total name length. The recursion also counts against the compiler's depth limit, which is 900 in GCC by default. For long lists, do the work on a `constexpr` array and build the result once with `std::index_sequence`.

## Follow-up questions

- **How would you reject repeated codes at compile time?** In `make_type_table`, `throw` if the slot is already taken. A `throw` reached during constant evaluation is a compile error. A `static_assert` on a separate check gives a clearer message.
- **Why not use `std::variant` and `std::visit`?** You'd still need to turn the code into the right alternative, which is what this table does. A variant is useful if you want to store decoded messages.
- **Can you avoid the copy?** Many real systems do, by casting the pointer to a struct whose fields are byte arrays with accessors, so that its alignment is 1. Strictly, no such object exists in the buffer until you create it. C++23 adds `std::start_lifetime_as` for that, and it also needs correct alignment.
- **What about byte order?** Many exchange protocols are big-endian, while x86 is little-endian. Swap each field in an accessor or in a decode step, with `__builtin_bswap32` or C++23's `std::byteswap`.
- **What does all this cost?** Longer compile times and harder error messages. Prefer `constexpr` functions to recursive templates when both work.
