Nobody is hired for their CMake. But a developer who can't fix a broken build, or pull an answer out of a log file in a minute, slows down everyone else. Questions about both come up in practical rounds.

You should know what compiling and linking are. If not, read [Compilation and linking](/learn/compilation-and-linking) first.

## What a build system does

A project is a graph. The program depends on object files, and those depend on source files and headers. A build system walks the graph and runs only the steps whose inputs changed. Make and Ninja mostly decide by comparing file times: if an input is newer than the output, the output is **stale**, and so is everything built from it.

This works only if the graph is complete. If `main.o` uses `book.h` and the graph doesn't say so, a change to the header leaves an old `main.o` behind. The program then mixes two versions of a struct, and that's undefined behaviour that no compiler reports. Modern tools avoid it by asking the compiler which headers it read (`-MMD`).

If "clean, then build" fixes a problem, the graph has a hole in it.

## CMake in one page

CMake doesn't compile anything. It reads `CMakeLists.txt` and writes files for a tool that does, such as Ninja.

```cmake
cmake_minimum_required(VERSION 3.20)
project(gateway CXX)

add_library(book STATIC src/book.cpp)
target_include_directories(book PUBLIC include)
target_compile_features(book PUBLIC cxx_std_20)

add_executable(gateway src/main.cpp)
target_link_libraries(gateway PRIVATE book)
```

Think in **targets**, the libraries and programs, and say what each one needs:

- `PRIVATE`: needed to build this target.
- `INTERFACE`: needed by whoever uses it.
- `PUBLIC`: both.

`book` marks its include folder `PUBLIC`, so `gateway` gets it by linking to `book`. It doesn't have to know where the headers are.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build
```

Two traps are worth knowing. With Make or Ninja, **if you don't set a build type, you get no optimisation at all**. People have published benchmarks of exactly that. And directory-wide commands such as `add_compile_options` only affect targets that are created **after** them.

| Build type | GCC flags |
|---|---|
| `Debug` | `-g` |
| `Release` | `-O3 -DNDEBUG` |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` |

`NDEBUG` removes every `assert`. If an assert has a side effect, the release build behaves differently.

## Making builds faster

- **Include less.** Forward-declare types in headers, and move includes into source files. A popular header is recompiled in every file that includes it.
- **Instantiate templates once**, with `extern template`.
- **Cache results** with `ccache`, and use Ninja, which runs steps in parallel by default.
- **Link-time optimisation** (`-flto`) goes the other way. It makes the build slower so that the compiler can inline across files.

## Shell for log files

A pipeline connects small programs, each reading lines and writing lines. Take this log:

```
10:00 AAPL 100
10:01 MSFT 50
10:02 AAPL 30
10:03 AAPL 5
```

How many lines are there per symbol?

```
cut -d' ' -f2 t.log | sort | uniq -c | sort -rn
      3 AAPL
      1 MSFT
```

`uniq` only merges **neighbouring** lines, so the first `sort` is essential. The last one puts the largest count first.

What is the total quantity per symbol? `awk` runs a small program on each line, with the fields in `$1`, `$2` and so on:

```
awk '{q[$2] += $3} END {for (s in q) print q[s], s}' t.log | sort -rn
135 AAPL
50 MSFT
```

| Tool | Job |
|---|---|
| `grep -c X`, `grep -v X` | Count matching lines, drop matching lines |
| `head`, `tail -f` | The start, or follow the end as it grows |
| `sort -k3 -n` | Sort by the third field, as numbers |
| `xargs -P 8` | Turn lines into arguments, 8 processes at a time |
| `sed 's/a/b/g'` | Replace text |

## Scripts that fail safely

By default, a shell script carries on after an error. Start with this:

```bash
#!/usr/bin/env bash
set -euo pipefail
```

- `-e` stops at the first command that fails, with some exceptions, such as inside an `if`.
- `-u` makes an unset variable an error. Without it, `rm -rf "$DIR/"*` with `DIR` unset starts deleting from the root. It doesn't catch a variable that's set but empty. For that, write `"${DIR:?}/"*`.
- `pipefail` makes a pipeline fail if any part of it does. Otherwise `false | cat` counts as a success.

Always put quotes around `"$variables"`. Without them, a file name with a space becomes two arguments. When a script needs a data structure or passes about 50 lines, use Python.

## Common mistakes

- **Benchmarking a build with no build type.** Check the actual flags with `ninja -v`.
- **Setting global flags** in `CMAKE_CXX_FLAGS` instead of on the target that needs them.
- **`uniq` without `sort`.**
- **`-march=native` on a build server.** The program may then crash with an illegal instruction on an older production machine.

## In an interview

You may be asked to find the ten busiest symbols in a log, live. Say each stage as you write it: "extract the field, sort so that equal lines are together, count them, sort by the count, take ten." If a build question comes up, talk about the graph: "A build is a topological sort, plus a rule for what's stale."
