## Task

Write a **slot map**: it keeps its values packed together in one array, and hands out small handles that stay valid as other values come and go.

```cpp
struct Handle { std::uint32_t index = 0; std::uint32_t generation = 0; };

template <class T>
class SlotMap {
public:
    Handle insert(T value);
    T* get(Handle h);             // nullptr if h is no longer valid
    bool erase(Handle h);         // false if h is no longer valid
    std::span<T> values();        // every live value, contiguous, in any order
    std::size_t size() const;
};
```

## Requirements

- A handle is valid from `insert` until its value is erased. After that it stays invalid for good, even if its slot is used again.
- A default-constructed `Handle` is never valid. Otherwise, `get` and `erase` are only given handles that came from the same map.
- `insert`, `get` and `erase` take O(1) time (amortised for `insert`).
- `erase` keeps `values()` contiguous, and must not shift the later values along.
- Slots are used again: inserting and erasing one value a million times must not make the map grow.
- `T` may be move-only. You can ignore a generation count wrapping round after 4 billion uses of one slot.

## Example

```cpp
SlotMap<int> m;
Handle a = m.insert(10);
Handle b = m.insert(20);
m.erase(a);
m.get(a);              // nullptr
*m.get(b);             // 20, although the value may have moved
Handle c = m.insert(30);
m.get(a);              // still nullptr, even if c uses a's old slot
```
