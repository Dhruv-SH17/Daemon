A C++ program with a memory error can work for months and then fail somewhere unrelated. The sanitizers turn most of those errors into an immediate, readable report. Interviewers like candidates who reach for them early, and this site runs them on every answer you submit.

## The sanitizers

A sanitizer is a compiler option that adds checks to your code. You rebuild, run your tests as usual, and read the report.

| Option | Finds | Rough cost |
|---|---|---|
| `-fsanitize=address` (ASan) | Out-of-bounds access, use after free, double free, leaks | 2x slower, 2 to 3x memory |
| `-fsanitize=undefined` (UBSan) | Signed overflow, bad shifts, misaligned access, null references | Usually small |
| `-fsanitize=thread` (TSan) | Data races, some deadlocks | 5 to 15x slower, 5 to 10x memory |
| `-fsanitize=memory` (MSan) | Reads of uninitialised memory. Clang only | About 3x slower |

ASan and UBSan work together, so use both by default. TSan can't be combined with ASan. Add `-g` for line numbers and `-O1` to keep the speed reasonable.

They share one limit: **they only see what runs**. A bug on a path that no test reaches isn't reported. That's why they work so well with random tests.

## Reading an ASan report

```cpp
std::vector<int> v{1, 2, 3};
int* p = &v[0];
v.push_back(4);
std::printf("%d\n", *p);
```

ASan stops at the last line. Shortened, it says:

```
ERROR: AddressSanitizer: heap-use-after-free
READ of size 4
    #0 in main asan.cpp:4
0x780c261e0010 is located 0 bytes inside of 12-byte region
freed by thread T0 here:
    ... std::vector<int>::_M_realloc_append
previously allocated by thread T0 here:
    ... std::vector<int>::vector
```

Read it in this order:

1. **The kind of error.** Use after free.
2. **The first stack**, for the line that made the bad access.
3. **The region**: "0 bytes inside" a 12-byte block. "0 bytes after" would mean one past the end.
4. **Who freed it**, and who allocated it. Here the vector grew and moved its elements, so `p` was left behind.

In each stack, skip the library frames and find the first line that's yours.

ASan works by keeping a map of which bytes are valid. It surrounds each block with **red zones** that must not be touched, and holds freed blocks in **quarantine** for a while so that they aren't reused at once. A wild access that jumps over a red zone into another live block isn't caught.

## UBSan and TSan

UBSan's messages explain themselves: `signed integer overflow: 2000000000 * 3 cannot be represented in type 'int'`. By default it prints and carries on. Add `-fno-sanitize-recover=all` to stop at the first error, so that a test fails.

A TSan report has two stacks: the two accesses that raced, at least one of them a write. For each, ask which lock or atomic was supposed to order them. TSan tracks happens-before relationships, so it can report a race even when the timing happened to work out in that run. It doesn't find logic errors. Three separate atomics that should change together won't be reported, and are still wrong.

## gdb, when it has already crashed

Sanitizers need a rebuild. A debugger works on what you have, including a process in production or a **core dump**, the saved memory of a dead one.

```
gdb ./app core            # look at a crash after the event
gdb -p 1234               # attach to a running process, which stops it
gdb --args ./app -x 5     # start a program under gdb
```

A few commands do most of the work:

| Command | Use |
|---|---|
| `bt` | The call stack |
| `frame 2`, `info locals`, `print x` | Look around in one frame |
| `thread apply all bt` | Every thread's stack: the first step for a hang |
| `break f if i == 3` | Stop only when a condition holds |
| `watch total` | Stop when a variable **changes**, and show who changed it |
| `next`, `step`, `finish`, `continue` | Move through the code |

`watch` deserves special mention. For "something is overwriting this value", it answers directly, because it uses the CPU's debug registers and runs at nearly full speed.

In an optimised build, variables show as `<optimized out>` and lines jump around. Build with `-O2 -g`, and use `-Og` if you can afford to.

**A hang** is usually one of two things. Attach and run `thread apply all bt`. If two threads are each waiting for a mutex, look for a lock order problem. If one thread is using 100% of a core, it's in an endless loop, and its stack says where.

## A method for any bug

1. **Reproduce it**, and make the case smaller until it's small enough to read.
2. **Run the sanitizers** before you theorise.
3. **Form one hypothesis** and test it. "If I'm right, then `count` is negative here."
4. If it used to work, use **`git bisect`** to find the commit. With 1,000 commits, that takes about 10 tests.
5. **Fix the cause**, then keep the small case as a test.

## Common mistakes

- **Adding a `printf` and seeing the bug vanish.** Timing and layout changed. That suggests a race or a memory error, not a fix.
- **Fixing the line that crashed.** The crash is where the damage was noticed. ASan shows where it was done.
- **Leaving sanitizers for the end.** Run them in every test build.
- **Shipping them.** They're for testing: they're slow, and the runtime isn't hardened against attackers.

## In an interview

You may be handed broken code and asked to talk through it. Say what you'd run and what you'd expect to see: "It crashes far from the cause, so I'd suspect heap corruption and rebuild with AddressSanitizer." For a hang, say "I'd attach gdb and get every thread's stack." Both show experience, which a guess at the bug doesn't.
