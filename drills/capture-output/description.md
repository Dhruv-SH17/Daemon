## Task

Run a program and return everything it writes to standard output.

```cpp
struct Output {
    std::string text;
    int status;  // the exit code, or 128 plus the signal number
};

Output capture(const std::vector<std::string>& argv);
```

## Requirements

- `argv[0]` is looked up in `PATH`. `argv` is never empty. If the program can't be started, the status is 127 and the text is empty.
- Capture the output byte for byte, whatever its length. It may contain zero bytes.
- The program inherits standard input and standard error unchanged.
- Leave no zombie and no open descriptor in the parent, and give the program no extra descriptors.
- You may assume that descriptors 0, 1 and 2 are open, that `pipe` and `fork` succeed, and that no signal interrupts you.
- `system`, `popen` and `posix_spawn` aren't allowed.

## Example

```cpp
capture({"echo", "hello"});            // {"hello\n", 0}
capture({"sh", "-c", "echo a; exit 3"});  // {"a\n", 3}
```
