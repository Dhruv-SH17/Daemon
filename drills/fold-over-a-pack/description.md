## Task

A **parameter pack** holds any number of arguments of any types. Write these four functions without recursion.

```cpp
template <class... Ts> auto sum_of(const Ts&... xs);
template <class T, class... Ts> bool is_one_of(const T& x, const Ts&... candidates);
template <class T, class... Ts> auto min_of(const T& first, const Ts&... rest);
template <class C, class... Ts> void push_all(C& container, Ts&&... xs);
```

## Requirements

- `sum_of` adds everything with the usual arithmetic conversions, so `sum_of(1, 0.5)` is `1.5`. With no arguments it returns `0`.
- `is_one_of` is `true` if `x == c` for any candidate. With no candidates it's `false`.
- `min_of` returns the smallest value, as the common type of all the arguments.
- `push_all` calls `push_back` once per argument, from left to right. Rvalues are moved in, not copied.

## Example

```cpp
sum_of(1, 2.5, 3);              // 6.5
is_one_of(venue, 'N', 'Q');     // true for either
min_of(3, 1.5, 2);              // 1.5
push_all(names, "bid", "ask");
```
