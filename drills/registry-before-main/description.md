## Task

Each message handler lives in its own `.cpp` file, and registers itself through a global object:

```cpp
// trade_handler.cpp
static const bool registered = register_handler('T', handle_trade);
```

The registry in the starter code keeps its map in a global. If `trade_handler.cpp` is initialised first, the map hasn't been constructed yet, and the registration is lost or crashes. Fix it.

```cpp
using HandlerFn = int (*)(int payload);

bool register_handler(char type, HandlerFn fn);        // false if the type is taken
std::optional<int> dispatch(char type, int payload);   // empty if there's no handler
std::size_t handler_count();
```

## Requirements

- All three functions work at any time, including from a global constructor that runs before any other in the program.
- The first registration of a type wins. Later ones return `false` and change nothing.
- The code goes in a header that many source files include, so it must be safe to include more than once in a program. The judge can't check this part.

## Example

```cpp
register_handler('T', [](int x) { return x * 2; });   // true
dispatch('T', 21);                                    // 42
dispatch('Z', 1);                                     // empty
```
