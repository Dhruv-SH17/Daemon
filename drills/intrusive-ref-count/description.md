## Task

An intrusive pointer keeps the count inside the object, so there's no separate control block. Write both halves.

```cpp
class RefCounted {                       // objects inherit from this
public:
    void add_ref() const noexcept;
    bool drop_ref() const noexcept;      // true if that was the last reference
    long ref_count() const noexcept;
};

template <class T>
class IntrusivePtr {
public:
    IntrusivePtr() noexcept;                       // null
    explicit IntrusivePtr(T* p) noexcept;          // takes a reference
    // copy and move, construct and assign, and a destructor
    T* get() const noexcept;
    T& operator*() const noexcept;
    T* operator->() const noexcept;
    explicit operator bool() const noexcept;
};
```

## Requirements

- A new object has a count of 0. Each non-null `IntrusivePtr` to it adds one.
- The pointer that drops the last reference deletes the object as a `T`. No virtual destructor is needed.
- Moving doesn't change the count, and leaves the source null.
- Self-assignment changes nothing.
- `sizeof(IntrusivePtr<T>) == sizeof(T*)`.
- Different threads may copy and destroy their own pointers to the same object at the same time, without a data race. Name the memory order of each operation on the count, and don't use fences.

## Example

```cpp
struct Order : RefCounted { int qty = 0; };

IntrusivePtr<Order> a(new Order);   // count 1
IntrusivePtr<Order> b = a;          // count 2
a = IntrusivePtr<Order>();          // count 1
```
