## Task

Write `encode`, which turns a value into the text of a FIX-like message field, and `Encodable`, which says whether a type is supported.

```cpp
template <class T> concept Encodable = /* encode accepts a const T& */;

template <...> std::string encode(const T& value);
```

| Type | Text |
|---|---|
| `bool` | `Y` or `N` |
| `char` | The character itself |
| Other integers | Decimal, such as `-42` |
| Any `enum` | Its underlying value, encoded by the rules above |
| Anything convertible to `std::string_view` | The text, unchanged |
| A range of any of the above | The elements, joined with commas |

## Requirements

- A range of ranges isn't supported, and neither is `std::vector<bool>`, whose elements are proxies (although a `const` one gives plain `bool`s). A range of strings is fine.
- `Encodable<T>` is `false` for everything else, such as `double`, `void*` or a struct with no conversions.
- Calling `encode` with an unsupported type must fail on its constraints, not with an error inside the body. The tests check that `requires { encode(x); }` agrees with `Encodable`.

## Example

```cpp
enum class Side : char { Buy = '1', Sell = '2' };

encode(Side::Buy);                 // "1"
encode(true);                      // "Y"
encode(std::vector{10, 20, 30});   // "10,20,30"
encode("AAPL");                    // "AAPL"
Encodable<double>;                 // false
```
