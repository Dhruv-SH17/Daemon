## Task

`std::pmr` containers take their memory from a `std::pmr::memory_resource` chosen at run time. Write one that uses a buffer supplied by the caller, and never the heap.

```cpp
class BufferResource : public std::pmr::memory_resource {
public:
    explicit BufferResource(std::span<std::byte> buffer) noexcept;
    std::size_t used() const noexcept;   // bytes from the start of the buffer to the cursor
};
```

## Requirements

- An allocation takes the first correctly aligned address at or after the cursor, and moves the cursor past the block. The buffer itself may start at any address.
- If the block doesn't fit, it throws `std::bad_alloc` and changes nothing.
- Freeing the **most recently allocated** block moves the cursor back to that block's start. Freeing any other block does nothing.
- A resource is only equal to itself.
- Don't use the heap or the standard resources.

## Example

```cpp
alignas(16) std::byte memory[1024];
BufferResource r(memory);
void* a = r.allocate(100, 1);    // used() == 100
void* b = r.allocate(50, 1);     // used() == 150
r.deallocate(a, 100, 1);         // not the last block: used() == 150
r.deallocate(b, 50, 1);          // the last block: used() == 100
std::pmr::vector<int> v(&r);     // lives in memory
```
