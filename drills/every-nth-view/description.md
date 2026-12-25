## Task

Write `EveryNth`, a view of items 0, n, 2n and so on of another range. (C++23 has this as `std::views::stride`. Here it's C++20.)

```cpp
template <std::ranges::view V>
    requires std::ranges::forward_range<V>
class EveryNth : public std::ranges::view_interface<EveryNth<V>> {
public:
    EveryNth(V base, std::ranges::range_difference_t<V> n);   // n >= 1
    auto begin();
    auto end();
};
```

The starter includes a deduction guide, so that `EveryNth(prices, 3)` works for a vector.

## Requirements

- `EveryNth` models `std::ranges::view` and `std::ranges::forward_range`.
- Its items are references to the original ones, so they can be changed through the view.
- It never moves an iterator past the end of the base range.
- It works on any forward range, including `std::forward_list` and a `filter` view, and other views can be applied to it.
- `begin` and `end` don't need to be `const`.

## Example

```cpp
std::vector v{10, 11, 12, 13, 14};
for (int x : EveryNth(v, 2)) std::cout << x << ' ';   // 10 12 14
for (int x : EveryNth(v, 3)) std::cout << x << ' ';   // 10 13
```
