## Task

One thread writes quotes, and one thread reads the **latest**. Older quotes can be skipped. Write it so that both sides are **wait-free**: no locks, no loops, no retries.

```cpp
template <class T>
class TripleBuffer {
public:
    void write(const T& value);  // writer thread only
    bool read(T& out);           // reader thread only
};
```

## Requirements

- `read` copies the newest value into `out` and returns `true` if anything has been written since the last successful `read`. Otherwise it returns `false` and leaves `out` alone.
- A value is never torn, and never older than one already read.
- Each function makes at most one copy of `T`, and performs a fixed number of atomic operations. No retry loops, and so no `compare_exchange`.
- Name the memory orders and don't use `seq_cst`.

`T` is default-constructible and copyable. Copying it may take a while, and copies must never overlap on the same buffer.

## Example

```cpp
TripleBuffer<int> latest;
int x = 0;
latest.read(x);    // false: nothing written yet
latest.write(1);
latest.write(2);
latest.read(x);    // true, x == 2: the 1 was skipped
latest.read(x);    // false: nothing new
```
