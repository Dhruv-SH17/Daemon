## Task

Write the two halves of a libc system call wrapper for x86-64 Linux.

```cpp
long raw_syscall(long number, long a1 = 0, long a2 = 0, long a3 = 0,
                 long a4 = 0, long a5 = 0, long a6 = 0);

long to_errno(long result);
```

## Requirements

**`raw_syscall`** enters the kernel with the `syscall` instruction in inline assembly, and returns what the kernel put in `rax`. It doesn't touch `errno`. libc's `syscall` function isn't allowed.

| Register | Holds |
|---|---|
| `rax` | the call number, then the result |
| `rdi`, `rsi`, `rdx`, `r10`, `r8`, `r9` | arguments 1 to 6 |
| `rcx`, `r11` | overwritten by the instruction |

**`to_errno`** converts that result to the C convention. The kernel reports an error as a value from -4095 to -1. For those, set `errno` to the positive code and return -1. Return any other value unchanged and leave `errno` alone, even if the value is negative.

## Example

```cpp
raw_syscall(SYS_getpid);            // same as getpid()
raw_syscall(SYS_close, -1);         // -EBADF
to_errno(raw_syscall(SYS_close, -1));  // -1, and errno is EBADF
```
