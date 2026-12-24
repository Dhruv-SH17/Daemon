## Task

Write the core of a buffered output stream, on top of the `write` system call.

```cpp
class BufferedWriter {
public:
    BufferedWriter(int fd, std::size_t capacity);  // capacity is at least 1
    ~BufferedWriter();                             // flushes
    BufferedWriter(const BufferedWriter&) = delete;
    BufferedWriter& operator=(const BufferedWriter&) = delete;

    bool append(std::string_view data);
    bool flush();
};
```

## Requirements

- Bytes reach the descriptor in the order they were appended. None are lost or repeated, even if `write` accepts only part of what it's given.
- `append` makes no system call while the data still fits in the buffer. If the data doesn't fit in the space left, flush the buffer first, then store the data.
- Data longer than `capacity` goes straight to `write` after the flush, in one piece. It isn't cut into pieces the size of the buffer.
- `flush` passes everything on to the kernel, and makes no system call if the buffer is empty.
- Retry if a signal interrupts `write`. On any other error, `append` or `flush` returns `false`. From then on, every call returns `false` and nothing more is written.
- The writer doesn't own the descriptor. Allocate only in the constructor.

## Example

```cpp
BufferedWriter w(fd, 4096);
for (int i = 0; i < 1000; ++i) w.append("8=FIX.4.2|");  // 10,000 bytes, 2 system calls so far
w.flush();                                              // the third
```
