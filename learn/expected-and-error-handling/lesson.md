Every function that can fail needs a way to say so. The choice affects how fast the failing path is, how easy the error is to ignore, and how readable the code is. "Do you use exceptions?" is a common question in low-latency interviews, and "never" is a weaker answer than knowing the costs.

## First, what kind of failure is it?

| Kind | Example | Response |
|---|---|---|
| A bug | An index past the end | `assert`, or stop. Carrying on makes it worse |
| Expected, and handled nearby | A malformed message, a rejected order | Return it |
| Rare, and handled far away | Out of memory, a missing config file | Throw it |

Most arguments about error handling come from mixing these up.

## Exceptions

A `throw` leaves the function at once. The program looks up the stack for a matching `catch`, and destroys each local object on the way. [RAII](/learn/object-lifetime) is what makes that safe.

**The good parts.** An error can't be ignored by accident, constructors can report failure, and the code in between doesn't mention errors at all.

**The cost.** On Linux and other common 64-bit platforms, a `try` block has no direct cost when nothing is thrown. The compiler writes tables that say what to clean up at each point, and nobody reads them until a throw. But a throw allocates the exception, then searches those tables one function at a time.

We measured a chain of three small functions, on a Zen 5 laptop with g++ 15 at `-O2`:

| | Success | Failure |
|---|---|---|
| Exception | about 7 ns | about 2,000 ns |
| `std::expected` | about 7 ns | about 8 ns |

So success costs the same here, and a failure costs hundreds of times more. It grows with the depth of the stack. The first throw in a program can take much longer, because the tables aren't in the cache yet. That's why trading code avoids throwing on the hot path: bad messages tend to arrive in bursts, at the worst time.

`noexcept` promises that a function doesn't throw. If it does, the program ends with `std::terminate`. It matters most on move constructors, because `std::vector` copies instead of moving without it: see [move semantics](/learn/move-semantics).

## Error codes

The oldest way: return a number, and put the result somewhere else.

```cpp
int rc = parse(text, &quantity);   // 0 means success
```

It's fast and works across languages, but nothing makes the caller look at `rc`. `[[nodiscard]]` on the function gives a warning if the result is ignored. The real result also has to go through an output parameter, which exists even when there's no value for it.

## `std::optional`

`std::optional<T>` holds a value or nothing. Use it when absence needs no explanation, such as looking up an order id that isn't there. If the caller will ask "why not?", it's the wrong type.

## `std::expected`

C++23's `std::expected<T, E>` holds a value or an error:

```cpp
enum class ParseError { empty, not_a_number, out_of_range };

std::expected<int, ParseError> parse_quantity(std::string_view text);

auto q = parse_quantity("250");
if (q) use(*q);
else   log(q.error());
```

To fail, `return std::unexpected(ParseError::empty);`. The value and the error share the same memory, with a flag to say which one is there. `std::expected<int, ParseError>` is 8 bytes, and nothing is allocated.

`*q` doesn't check, and using it without a value is undefined behaviour. `q.value()` checks, and throws `std::bad_expected_access` if there's no value.

Keep `E` small. An `enum` is ideal. A `std::string` in there makes every result larger: `std::expected<int, std::string>` is 40 bytes.

## Chaining

Checking after each step is clear, but long. Three functions join the steps:

```cpp
auto reply = parse(text)
    .and_then(check_limits)          // Order -> expected<Order, Reject>
    .and_then(send)                  // Order -> expected<long, Reject>
    .transform([](long id) { return "ACK " + std::to_string(id); });
```

| Call | Runs on | Your function returns |
|---|---|---|
| `and_then` | a value | an `expected` |
| `transform` | a value | a plain value |
| `or_else` | an error | an `expected` |

After the first failure, the later functions don't run, and the error comes out at the end. For steps that need several earlier results, plain `if (!q) return std::unexpected(q.error());` is often easier to read.

## Choosing

- **On the hot path, or with input from outside:** return an `expected` or a code. Failure is normal there.
- **At start-up, and in constructors:** throw. Nobody minds 2 microseconds, and a half-built object is worse.
- **At the edge of a library** called from C or Python: catch everything, and turn it into a code. An exception mustn't cross into code that doesn't know about them.
- **Follow the project.** Some firms build with `-fno-exceptions`. Then `new` ends the program when it fails, and many standard library errors do too.

Whatever you return, think about what state you leave behind. The **strong guarantee** says that a failed call changes nothing. The **basic guarantee** says only that nothing leaks and every object is still valid. These apply to returned errors as much as to thrown ones.

## Common mistakes

- **Throwing for ordinary results**, such as a symbol that isn't in a map.
- **`catch (...) {}`**, which hides the error from everyone.
- **Catching by value.** It copies, and cuts a derived exception down to its base. Catch by `const` reference.
- **Reading `*result` before checking it.** It compiles, and often seems to work.
- **Changing state, then finding the error.** Do all the checks first.

## In an interview

Expect "exceptions or error codes?". Say what kind of failure it is first, then the cost: "They're close to free until they're thrown, and then they cost microseconds. So I use them for start-up and for the truly rare, and `expected` for anything a client can cause."

If you're asked to implement `expected`, the difficult part is assignment. When building the new value throws, the old error has to be put back.
