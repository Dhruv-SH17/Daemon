## Task

These two functions are the heart of every growable container. Write them.

```cpp
template <class T>
void end_lifetimes(T* first, T* last) noexcept;

template <class T>
T* copy_to_raw(const T* first, const T* last, T* out);
```

## Requirements

- `end_lifetimes` runs the destructor of every object in `[first, last)`. It doesn't free memory.
- `copy_to_raw` copy-constructs each object of `[first, last)` into the raw memory at `out`, in order. It returns a pointer to one past the last new object.
- The memory at `out` is big enough and correctly aligned, but holds no objects. The ranges don't overlap.
- If a copy constructor throws, `copy_to_raw` destroys the copies it has made and lets the exception out. The source isn't changed.
- Both do nothing for an empty range.
- Don't use the standard library's `uninitialized_*` or `destroy*` functions.

## Example

```cpp
std::string from[2] = {"bid", "ask"};
alignas(std::string) std::byte raw[2 * sizeof(std::string)];
auto* out = reinterpret_cast<std::string*>(raw);

std::string* end = copy_to_raw(from, from + 2, out);  // end == out + 2
end_lifetimes(out, end);
```
