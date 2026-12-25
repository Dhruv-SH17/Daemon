## Task

Write the path of an order from text to an acknowledgement. Each step can fail. This drill uses C++23.

```cpp
struct Order { std::string symbol; int quantity; };
enum class Reject { malformed, too_large, venue_busy, venue_closed };

std::expected<std::string, Reject> submit(std::string_view text, auto&& parse, auto&& check, auto&& send);
```

The steps are passed in:

| Step | Call | Returns |
|---|---|---|
| `parse` | `parse(text)` | `std::expected<Order, Reject>` |
| `check` | `check(order)`, with a `const Order&` | `std::expected<void, Reject>` |
| `send` | `send(order)`, with a `const Order&` | `std::expected<long, Reject>`, the order's id |

## Requirements

- Run the steps in that order. When one fails, return its error, and don't run any later step.
- If `send` fails with `venue_busy`, call it once more, and use that result whatever it is. Don't repeat any other step, or any other error.
- On success, return `"ACK "` followed by the id.

Try to write it without a single `if` on a result. It's allowed, but the chain is the point.

## Example

If the steps succeed and the id is 42, the result is `"ACK 42"`. If `check` returns `too_large`, that's the result, and `send` is never called.
