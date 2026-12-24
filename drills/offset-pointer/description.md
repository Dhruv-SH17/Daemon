## Task

Two processes can map the same shared memory at different addresses, so an ordinary pointer stored inside it is wrong in one of them. Write a pointer that stores the distance from itself to its target.

```cpp
template <class T>
class OffsetPtr {
public:
    OffsetPtr();                              // null
    OffsetPtr(T* p);
    OffsetPtr(const OffsetPtr& other);
    OffsetPtr& operator=(const OffsetPtr& other);

    T* get() const;
    T& operator*() const;
    T* operator->() const;
    explicit operator bool() const;
};
```

## Requirements

- If a block of memory holds both the pointer and its target, the pointer still works when the block is mapped, or its bytes are copied, at another address.
- Copying or assigning an `OffsetPtr` gives one that points to the **same object**, wherever the copy lives.
- Null is distinct from every real target, including the `OffsetPtr`'s own address.
- The object is 8 bytes. Assigning a `T*` works, through the constructor. `T` may be incomplete where `OffsetPtr<T>` is a member of it.
- Objects of type `T` have an alignment of at least 2.

## Example

```cpp
struct Node { int value; OffsetPtr<Node> next; };
// a[0].next = &a[1], then memcpy the array a to b:
b[0].next.get() == &b[1];   // true
```
