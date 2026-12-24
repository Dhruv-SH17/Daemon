## Prerequisites

**What you should already know**

- How `std::vector` grows
- Placement new, and calling a destructor by hand
- The rule of five

**What to study first**

- [`std::allocator`](https://en.cppreference.com/w/cpp/memory/allocator), the simplest way to get raw, correctly aligned memory
- [Placement new](https://en.cppreference.com/w/cpp/language/new#Placement_new)
- In Daemon: problems 9, Vector with the Strong Exception Guarantee, and 10, String with a Small-Buffer Optimisation

## Task

Implement `SmallVector<T, N>`. It stores up to `N` elements inside the object, and moves to the heap only when a further element arrives.

```cpp
template <class T, std::size_t N>
class SmallVector {
public:
    SmallVector() noexcept;
    SmallVector(const SmallVector& other);
    SmallVector(SmallVector&& other) noexcept;
    SmallVector& operator=(const SmallVector& other);
    SmallVector& operator=(SmallVector&& other) noexcept;
    ~SmallVector();

    void push_back(const T& value);
    void push_back(T&& value);
    template <class... Args> T& emplace_back(Args&&... args);  // returns the new element
    void pop_back() noexcept;             // precondition: not empty
    void clear() noexcept;                // keeps the capacity
    void reserve(std::size_t n);          // never shrinks

    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;    // N while inline
    bool empty() const noexcept;
    bool is_inline() const noexcept;          // true if the elements are inside the object
    T* data() noexcept;                       // and a const version
    T& operator[](std::size_t i) noexcept;    // and a const version, no bounds check
    T* begin() noexcept;                      // and end(), plus const versions
};
```

## Requirements

**Storage**

- Holding `N` elements or fewer never allocates, unless `reserve` asked for more.
- Unused capacity holds no `T` objects, so `T` needn't be default-constructible.
- When full, the capacity at least doubles, with one allocation.
- Once on the heap, it stays there until it's moved from, assigned to or destroyed. `pop_back` and `clear` don't bring it back.
- `sizeof(SmallVector<int, 8>)` is at most 56 bytes: the elements, and three words.
- Elements are correctly aligned, even if `T` is `alignas(64)`.

**Moving**

- Moving from a vector on the heap takes its memory. No element is moved, and nothing is allocated.
- Moving from an inline vector moves the elements one by one. Nothing is allocated.
- Either way, the source ends up empty and inline, and can be used again.

**Safety**

- `v.push_back(v[0])` and `v.push_back(std::move(v[0]))` work, even when they cause growth.
- If copying or constructing an element throws in `push_back`, `emplace_back` or copy assignment, the vector is unchanged. If it throws in the copy constructor, nothing leaks.
- When the vector grows, the existing elements are moved, not copied.
- Self-assignment, by copy or by move, changes nothing.

## Constraints

- `N` is at least 1.
- Moving and destroying a `T` never throws. `T` may be move-only, if nothing copies the vector.
- `reserve` is never asked for more than memory can hold.

## Example

```cpp
SmallVector<int, 2> v;
v.push_back(1);
v.push_back(2);     // still inline, no allocation
v.push_back(3);     // moves to the heap: capacity is at least 4
v.is_inline();      // false
```

## Why this matters

Many lists on a hot path are nearly always short: the fills for one order, the legs of a spread, the orders at a price level. With `std::vector`, each one costs a heap allocation, and a cache miss to reach the elements. Inline storage avoids both. LLVM, Boost and Abseil all have a container like this.

The price is a larger object and a more expensive move. The interview question is whether you can keep the two cases apart in every operation, and say when the trade is worth it.
