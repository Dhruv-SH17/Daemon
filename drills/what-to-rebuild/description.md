## Task

Write the core of a tool like Make or Ninja. Given every file, what it's built from and when it last changed, return the targets to rebuild, in an order that works.

```cpp
struct Target {
    std::string name;
    std::vector<std::string> deps;   // empty for a source file
    std::int64_t mtime;              // when it last changed, or -1 if it doesn't exist
};

std::vector<std::string> rebuild_list(const std::vector<Target>& targets);
```

## Requirements

- A target with `deps` is **stale** if it doesn't exist, if any of its deps has a **newer** `mtime`, or if any of its deps is itself stale. Equal times aren't stale.
- Source files always exist and are never rebuilt.
- Return every stale target exactly once, after any stale targets it depends on. Any such order is accepted.
- Every name in `deps` is also in `targets`, and names are unique. `targets` can be in any order.
- Throw `std::runtime_error` if there's a cycle anywhere in the graph, including a target that depends on itself.
- Take O(targets + deps) time, on average.

## Example

```cpp
rebuild_list({{"app",    {"main.o", "book.o"}, 50},
              {"main.o", {"main.cpp"},         40},
              {"book.o", {"book.cpp"},         40},
              {"main.cpp", {}, 10},
              {"book.cpp", {}, 45}});   // {"book.o", "app"}
```

`app` is newer than everything it's built from, but `book.o` is about to change.
