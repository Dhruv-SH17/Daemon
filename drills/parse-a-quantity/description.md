## Task

Parse an order quantity. Bad input from a client is normal, so report it in the return value. This drill uses C++23.

```cpp
enum class ParseError { empty, not_a_number, out_of_range };

std::expected<int, ParseError> parse_quantity(std::string_view text) noexcept;
```

## Requirements

Check in this order:

1. No characters: `empty`.
2. Anything other than the digits `0` to `9`, anywhere: `not_a_number`. That includes spaces and signs.
3. A value below 1 or above 1,000,000, however many digits it has: `out_of_range`.
4. Otherwise, return the value. Leading zeros are allowed.

## Example

| Input | Result |
|---|---|
| `"250"` | 250 |
| `""` | `empty` |
| `"-5"` | `not_a_number` |
| `"99999999999"` | `out_of_range` |
