## Task

A **type trait** is a template that answers a question about a type, or changes one type into another, at compile time. Write these in the namespace `my`.

```cpp
namespace my {
template <class A, class B> inline constexpr bool is_same_v;
template <class T>          inline constexpr bool is_pointer_v;
template <class T, template <class...> class Template>
                            inline constexpr bool is_specialisation_of_v;

template <class T> using remove_reference_t;
template <class T> using remove_const_t;
template <bool C, class A, class B> using conditional_t;   // A if C, otherwise B
}
```

## Requirements

- `is_same_v` is `true` only for exactly the same type. `int` and `const int` differ.
- `is_pointer_v` is `true` for `T*` and `T* const`.
- `is_specialisation_of_v<std::vector<int>, std::vector>` is `true`. It's `false` for references, const types and other templates.
- `remove_reference_t` handles `T&` and `T&&`.
- `remove_const_t` removes only the top-level `const`. So `const int` becomes `int`, but `const int*` is unchanged, because the pointer itself isn't const.
- Don't use the standard library's traits.

## Example

```cpp
my::is_same_v<my::remove_reference_t<int&&>, int>;             // true
my::is_specialisation_of_v<std::map<int, int>, std::vector>;   // false
```
