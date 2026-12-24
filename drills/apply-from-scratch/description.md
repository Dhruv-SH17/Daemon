## Task

Unpacking a tuple into separate arguments is the trick behind `std::apply`, `std::thread` and most deferred calls. Write it.

```cpp
template <class F, class Tuple>
decltype(auto) apply_tuple(F&& f, Tuple&& t);     // f(get<0>(t), get<1>(t), ...)

template <class Tuple, class F>
void for_each_in(Tuple&& t, F&& f);               // f(get<0>(t)); f(get<1>(t)); ...
```

## Requirements

- `apply_tuple` returns exactly what `f` returns, including references.
- Elements of an lvalue tuple are passed as lvalues, and `f` may change them. Elements of an rvalue tuple are passed as rvalues, so move-only values can be moved out.
- `for_each_in` visits the elements in order. The types may all differ.
- Both work with an empty tuple. Neither copies an element.
- Don't use `std::apply`.

## Example

```cpp
std::tuple<int, double> order{100, 9.5};
apply_tuple([](int qty, double px) { return qty * px; }, order);   // 950.0
for_each_in(order, [](auto& x) { x += 1; });                       // {101, 10.5}
```
