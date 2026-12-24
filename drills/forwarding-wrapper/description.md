## Task

Write `counted_call`, which counts a call and passes everything through unchanged. Timers, loggers and retry wrappers all have this shape.

```cpp
template <class F, class... Args>
/* what f returns */ counted_call(long& calls, F&& f, Args&&... args);
```

## Requirements

- Add 1 to `calls`, then call `f` with the arguments, and return what it returns.
- Rvalue arguments arrive as rvalues, and lvalue arguments as lvalues. The wrapper itself never copies or moves an argument.
- The return type is exactly `f`'s. If `f` returns `int&`, so does `counted_call`. If it returns `void`, that works too.
- If `f` throws, the exception passes through. The call still counts.

## Example

```cpp
long calls = 0;
std::vector<int> v{1, 2, 3};
auto first = [](std::vector<int>& x) -> int& { return x[0]; };

counted_call(calls, first, v) = 9;   // v[0] == 9, calls == 1
```
