A template is a recipe for code. The compiler writes a separate function or class for each set of types you use, so the result can be as fast as hand-written code. Low-latency C++ uses this to make decisions before the program runs.

## Instantiation

```cpp
template <class T>
T clamp_qty(T q, T max) { return q > max ? max : q; }

clamp_qty(5, 10);     // the compiler generates clamp_qty<int>
clamp_qty(5, 10L);    // error: T can't be both int and long
```

Generating a version is called **instantiation**. It needs the full definition, so templates live in headers. Only the members you use of a class template are instantiated.

A template body is checked twice: once when it's parsed, and again for the actual types. That's why an error can appear deep inside a library.

## Deduction

| Parameter | Passing a `const int` lvalue | `T` is |
|---|---|---|
| `T x` | A copy | `int` |
| `const T& x` | A reference | `int` |
| `T&& x` | A forwarding reference | `const int&` |

So `std::is_reference_v<T>` tells you, in the last case, whether an lvalue was passed.

## Overload resolution

The compiler collects every candidate, drops the ones that don't fit, and ranks the rest. An exact match beats a promotion, which beats a standard conversion, which beats a user-defined conversion. That's why passing `"NVDA"` to overloads for `bool` and `const std::string&` picks **`bool`**: pointer to `bool` is a standard conversion.

If substituting the types into the **signature** fails, the candidate is silently dropped. This rule is **SFINAE** (substitution failure is not an error). A failure inside the **body** is a hard error.

## Specialisation

You can supply a different version for some types. A **partial specialisation** matches a pattern. Most type traits are just this:

```cpp
template <class T> inline constexpr bool is_pointer_v     = false;
template <class T> inline constexpr bool is_pointer_v<T*> = true;

template <class T> struct remove_reference      { using type = T; };
template <class T> struct remove_reference<T&>  { using type = T; };
template <class T> struct remove_reference<T&&> { using type = T; };
```

Function templates can't be partially specialised. Overload them instead. Avoid full specialisations of them too. They don't take part in overload resolution, so another overload may be chosen before yours is considered.

Inside a template, write `typename X<T>::type` when a name that depends on `T` is a type. Without it, the compiler assumes it's a value. C++20 lets you leave it out where only a type could appear, such as a member's declaration.

## `if constexpr`

An ordinary `if` compiles both branches, so both must be valid for `T`. Inside a template, `if constexpr` discards the branch not taken when the condition depends on `T`:

```cpp
if constexpr (std::is_pointer_v<T>) use(*v);   // not compiled for int
else                                use(v);
```

## Parameter packs

A **pack** holds any number of arguments. `pattern...` repeats the pattern for each one, and a **fold expression** joins them with an operator:

```cpp
template <class... Ts>
auto sum(const Ts&... xs) { return (xs + ... + 0); }   // x1 + (x2 + (x3 + 0))

template <class... Ts>
void log_all(const Ts&... xs) { (log(xs), ...); }      // in order
```

An empty pack is only allowed for `&&`, `||` and the comma, unless you give a starting value.

To unpack a tuple, you need a pack of indices. `std::make_index_sequence<3>` carries `0, 1, 2`, so `std::get<I>(t)...` becomes three arguments. `std::apply` works this way.

## The costs

Each instantiation is compiled again in every source file that uses it, then the linker discards duplicates. Many types also mean more machine code, which can hurt the instruction cache. [Compilation, linking and LTO](/learn/compilation-and-linking) covers the remedies.

## Common mistakes

- **Using `if` where `if constexpr` is needed.**
- **Specialising a function template** instead of overloading it.
- **Putting a template's definition in a `.cpp` file.** Other files get "undefined reference".
- **Recursion where a fold will do.**

## In an interview

You may be asked to write a trait, or to unpack a tuple. Start with the general case, then add the pattern that differs.

Worth saying: "Partial specialisation is pattern matching on types, and a fold expression replaces the recursion we used to write."
