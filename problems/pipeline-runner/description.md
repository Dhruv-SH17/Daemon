## Prerequisites

**What you should already know**

- What a process and a file descriptor are, and that `fork` copies the descriptor table
- How `cmd1 | cmd2` behaves in a shell

**What to study first**

- In Daemon: the lessons [Processes and threads](/learn/processes-and-threads) and [Inter-process communication](/learn/inter-process-communication), with their drills
- [pipe(7)](https://man7.org/linux/man-pages/man7/pipe.7.html), especially the parts on capacity, end of file and `SIGPIPE`
- [poll(2)](https://man7.org/linux/man-pages/man2/poll.2.html), and non-blocking descriptors

## Task

Run a pipeline, as a shell does for `cat | sort | uniq`. Give it input from a string, and collect its output.

```cpp
struct PipelineResult {
    std::string output;         // everything the last program wrote to standard output
    std::vector<int> statuses;  // one for each program, in order
};

PipelineResult run_pipeline(const std::vector<std::vector<std::string>>& commands,
                            std::string_view input);
```

## Requirements

- `commands` holds at least one command. Each is a program, looked up in `PATH`, followed by its arguments.
- All the programs run **at the same time**. The first reads `input` on its standard input, then end of file. Each of the others reads what the one before it writes. Standard error isn't redirected.
- `input` and the output may be of any size, up to many megabytes, and may contain zero bytes.
- A status is the program's exit code, or 128 plus the signal number if a signal killed it. If a program can't be started, its status is 127, and the rest of the pipeline still runs, reading an empty input from it.
- A program may exit without reading all of its input. That isn't an error, and it mustn't kill the caller or cut off the output.
- Return when the output has ended and every program has exited.

**Leave no trace in the caller:**

- No zombie, and no descriptor left open. Children that the caller already had are left alone.
- The signal actions and the signal mask are the same afterwards, and no `SIGPIPE` is left pending.

**Give each program a clean start:**

- It has no descriptors from you apart from its standard streams.
- It starts with the signal mask and actions that the caller had, so `SIGPIPE` still ends it as usual.

## Constraints

- `system`, `popen` and `posix_spawn` aren't allowed.
- The caller has one thread, descriptors 0, 1 and 2 are open, and `SIGPIPE` has its default action and isn't blocked.
- Don't write temporary files.
- If a pipe or a process can't be created, you may throw `std::system_error`. The tests don't check that case.

## Example

```cpp
auto r = run_pipeline({{"sort"}, {"uniq", "-c"}, {"head", "-n", "1"}}, "b\na\nb\na\na\n");
r.output;     // "      3 a\n"
r.statuses;   // {0, 0, 0}

run_pipeline({{"sh", "-c", "cat; exit 4"}, {"wc", "-c"}}, "hello").statuses;  // {4, 0}
```

## Why this matters

This is the classic systems programming exercise. It's short to state, and it needs a precise model of descriptors, processes and buffers. Nearly every mistake shows up as a hang, and only with certain sizes of input, so you have to reason about it and not just test it.

The same skills apply to any program that supervises others: who holds which end of a pipe, when a reader sees end of file, and what happens when the other side dies.
