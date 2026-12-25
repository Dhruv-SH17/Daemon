## Task

A strategy library is called from C and Python, which can't receive C++ exceptions. Write the function that runs a call and reports what happened.

```cpp
enum Status { kOk = 0, kBadArgument = 1, kNoMemory = 2, kFailed = 3, kUnknown = 4 };

template <class F>
int call_safely(F&& f, char* message, std::size_t size) noexcept;
```

## Requirements

- Call `f()` once, and ignore anything it returns.
- Return `kOk` if it doesn't throw. Otherwise, return:

| Thrown | Status | Message |
|---|---|---|
| `std::invalid_argument`, or a type derived from it | `kBadArgument` | its `what()` |
| `std::bad_alloc`, or derived | `kNoMemory` | its `what()` |
| Any other `std::exception` | `kFailed` | its `what()` |
| Anything else | `kUnknown` | `unknown error` |

- `message` points to `size` bytes. Write as much of the message as fits, always followed by a zero byte. On success, write an empty string.
- If `size` is 0, write nothing. `message` may then be null.
- No exception ever leaves the function.

## Example

```cpp
char text[8];
int rc = call_safely([] { throw std::runtime_error("no such account"); }, text, sizeof text);
// rc == kFailed, text == "no such"
```
