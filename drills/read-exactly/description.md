## Task

Fill a buffer from a blocking descriptor, such as a pipe or a TCP socket.

```cpp
ssize_t read_exactly(int fd, void* buffer, std::size_t n);
```

## Requirements

- Keep reading until `n` bytes have arrived, then return `n`. Never read more than `n`.
- At end of file, return the number of bytes read so far, which may be 0.
- If a signal interrupts `read`, carry on.
- On any other error, return -1 and leave `errno` as `read` set it.
- If `n` is 0, return 0.

## Example

```cpp
// The other end writes "ab", then later "cde", then closes.
read_exactly(fd, buf, 4);  // 4, "abcd"
read_exactly(fd, buf, 4);  // 1, "e"
read_exactly(fd, buf, 4);  // 0
```
