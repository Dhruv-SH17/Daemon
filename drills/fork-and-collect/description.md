## Task

Run a function in a child process, wait for it, and report how it ended.

```cpp
struct ExitInfo {
    bool signalled;  // true if a signal killed the child
    int code;        // the signal number if so, otherwise the exit code
};

template <class F>
ExitInfo run_in_child(F f);  // f() returns an int from 0 to 255
```

## Requirements

- `f` runs in a new process, so nothing it does to memory can be seen by the caller. Its return value becomes the child's exit code.
- If `f` throws, the exit code is 125.
- The child ends as soon as `f` does. It must not run exit handlers (`atexit`) that the parent registered.
- Wait for **this** child only. The caller may have other children, and still needs their statuses.
- Leave no zombie. If a signal interrupts the wait, carry on waiting.
- If `fork` fails, throw `std::system_error`.

## Example

```cpp
int x = 1;
ExitInfo a = run_in_child([&] { x = 99; return 7; });
// a is {false, 7}, and x is still 1
ExitInfo b = run_in_child([] { ::raise(SIGKILL); return 0; });
// b is {true, SIGKILL}
```
