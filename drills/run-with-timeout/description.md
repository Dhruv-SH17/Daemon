## Task

Run a program, and stop it if it takes too long.

```cpp
struct Outcome {
    bool timed_out;
    int status;   // the exit code, or 128 plus the signal number
};

Outcome run_with_timeout(const std::vector<std::string>& argv, int timeout_ms);
```

## Requirements

- `argv[0]` is looked up in `PATH`. If it can't be started, the status is 127.
- If the program ends in time, return `{false, status}` promptly: within about 50 ms of its end.
- Otherwise, send `SIGKILL` to it **and to every process that it started**, and return `{true, 128 + SIGKILL}`. Assume that they stay in the process group you gave them.
- Don't spin or poll in a loop with short sleeps. The tests measure CPU time and count wake-ups.
- Leave no zombie and no open descriptor.
- The caller has one thread, and doesn't handle `SIGCHLD`. You may assume that `fork` succeeds and that no signal interrupts you.
- `system`, `popen` and `posix_spawn` aren't allowed.

## Example

```cpp
run_with_timeout({"sh", "-c", "exit 3"}, 1000);  // {false, 3}
run_with_timeout({"sleep", "60"}, 100);          // {true, 137}, after about 100 ms
```
