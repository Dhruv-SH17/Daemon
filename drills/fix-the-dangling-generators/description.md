## Task

Both generators below work in some callers and crash in others. Fix them, without changing how they're called. This drill uses C++23, for `std::generator`.

```cpp
std::generator<std::string> fields(/* a message */);   // the parts between '|' characters
std::generator<long> ladder(long best, long tick);     // best, best - tick, best - 2 * tick, ...
```

## Requirements

- `fields(message)` works with a named string, a temporary or a string literal. The result can be read after the message has gone. `"a||b"` gives `a`, an empty string, and `b`. An empty message gives one empty string.
- `ladder` never ends. The result can be read after the call.
- Both stay lazy. They're still generators, and don't build a list first.

## Example

```cpp
for (const std::string& f : fields(std::string("35=D|38=100"))) std::cout << f << '\n';
for (long p : ladder(100, 5) | std::views::take(3)) std::cout << p << ' ';   // 100 95 90
```
