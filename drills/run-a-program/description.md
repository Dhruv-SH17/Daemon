## Task

Run a program and wait for it to end.

```cpp
int spawn_and_wait(const std::vector<std::string>& argv);
```

## Requirements

- `argv[0]` is the program, looked up in `PATH`. The rest are its arguments. `argv` is never empty.
- Return the program's exit code, or 128 plus the signal number if a signal killed it.
- If the program **can't be started**, throw `std::system_error` whose code is the `errno` from the exec, such as `ENOENT`. A program that starts and then exits with 127 is not a failure to start, so return 127.
- The program gets the caller's standard streams, and no extra descriptors from you.
- Leave no zombie and no open descriptor in the parent, on any path.
- Use `fork` and one of the `exec` functions. `system`, `popen` and `posix_spawn` aren't allowed.

## Example

```cpp
spawn_and_wait({"true"});                // 0
spawn_and_wait({"sh", "-c", "exit 7"});  // 7
spawn_and_wait({"no-such-program"});     // throws system_error, code ENOENT
```
