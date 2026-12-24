## Task

Write the two functions that every bump allocator is made of.

```cpp
std::uintptr_t align_up(std::uintptr_t address, std::size_t align);

void* carve(std::byte*& cursor, std::byte* end, std::size_t size, std::size_t align);
```

## Requirements

- `align_up` returns the smallest multiple of `align` that is at least `address`. `align` is a power of two. The result won't overflow.
- `carve` finds the first aligned address at or after `cursor`. If `size` bytes fit between there and `end`, it moves `cursor` to just past them and returns the address.
- If they don't fit, it returns `nullptr` and leaves `cursor` alone. This must be right for any `size`, including `SIZE_MAX`.
- Taking exactly the last byte is allowed.

## Example

```cpp
align_up(13, 8);     // 16
align_up(16, 8);     // 16

alignas(16) std::byte buf[16];
std::byte* cur = buf;
carve(cur, buf + 16, 1, 1);   // buf, and cur is buf + 1
carve(cur, buf + 16, 8, 8);   // buf + 8, and cur is buf + 16
carve(cur, buf + 16, 1, 1);   // nullptr: full
```
