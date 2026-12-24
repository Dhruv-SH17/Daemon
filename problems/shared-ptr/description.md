## Prerequisites

**What you should already know**

- How to use `std::shared_ptr` and `std::weak_ptr`, and how weak pointers break cycles
- How to write a `unique_ptr`
- Virtual functions, and `std::atomic`

**What to study first**

- [`std::shared_ptr` implementation notes](https://en.cppreference.com/w/cpp/memory/shared_ptr#Implementation_notes), which describe the control block
- [`std::make_shared`](https://en.cppreference.com/w/cpp/memory/shared_ptr/make_shared), and what it saves
- [Memory order](https://en.cppreference.com/w/cpp/atomic/memory_order), especially acquire and release on a read-modify-write
- [`compare_exchange_weak`](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange)
- In Daemon: problems 2, Implement UniquePtr, then 14, Test-and-Test-and-Set Spinlock

## Task

Implement a reference-counted `SharedPtr<T>`, its companion `WeakPtr<T>`, and `MakeShared`.

```cpp
template <class T>
class SharedPtr {
public:
    SharedPtr() noexcept;                                      // empty
    template <class Y> explicit SharedPtr(Y* p);               // frees with `delete p`
    template <class Y, class D> SharedPtr(Y* p, D deleter);    // frees with `deleter(p)`
    SharedPtr(const SharedPtr& other) noexcept;
    SharedPtr(SharedPtr&& other) noexcept;
    template <class Y> SharedPtr(const SharedPtr<Y>& other) noexcept;  // if Y* converts to T*
    template <class Y> SharedPtr(SharedPtr<Y>&& other) noexcept;
    SharedPtr& operator=(const SharedPtr& other) noexcept;
    SharedPtr& operator=(SharedPtr&& other) noexcept;
    ~SharedPtr();

    void reset() noexcept;
    T* get() const noexcept;
    T& operator*() const noexcept;
    T* operator->() const noexcept;
    explicit operator bool() const noexcept;
    long use_count() const noexcept;        // 0 if empty
};

template <class T>
class WeakPtr {
public:
    WeakPtr() noexcept;
    WeakPtr(const SharedPtr<T>& shared) noexcept;
    // copy and move, as for SharedPtr
    SharedPtr<T> lock() const noexcept;     // empty if the object is gone
    bool expired() const noexcept;
    void reset() noexcept;
};

template <class T, class... Args>
SharedPtr<T> MakeShared(Args&&... args);
```

## Requirements

**Ownership**

- The object is destroyed exactly once, as soon as the last `SharedPtr` to it goes, even if a `WeakPtr` still exists. The control block (the counts and the deleter) is freed once no `SharedPtr` or `WeakPtr` is left.
- `reset()` gives up ownership and leaves the pointer empty. So does moving from it.
- Self-assignment, by copy or by move, changes nothing.
- Assignment works even if giving up the old object destroys the right-hand side. For a list node with a `SharedPtr<Node> next`, `head = head->next` is valid.

**Type erasure**

- The deleter isn't part of the pointer's type. Pointers with different deleters can be assigned to each other.
- The object is freed as the type it was created with. `SharedPtr<Base>(new Derived)`, or a `SharedPtr<Derived>` converted to `SharedPtr<Base>`, runs `~Derived` even if `~Base` isn't virtual.
- `sizeof(SharedPtr<T>)` and `sizeof(WeakPtr<T>)` are at most 16 bytes.

**MakeShared**

- It makes exactly one allocation, for the object and the control block together.
- It constructs the object as `T(args...)`, with the arguments forwarded. If the constructor throws, the exception is passed on and nothing leaks.

**Threads**

- Different threads may use different `SharedPtr` and `WeakPtr` objects that share one control block, at the same time and without locks. Access to a single `SharedPtr` object from several threads, where one modifies it, is the caller's problem.
- If one thread drops the last `SharedPtr` while another calls `lock()`, then `lock()` returns either a valid pointer that keeps the object alive, or an empty one.
- Everything a thread did to the object before giving up its reference is visible to the thread that destroys it.

## Constraints

- `T` is a non-array object type. Destructors and deleters don't throw.
- Standard shared pointers, locks and semaphores aren't allowed.
- The behaviour of a non-empty `SharedPtr` built from a null pointer isn't tested.
- If allocating the control block fails, the pointer passed in should be freed. This isn't tested.

## Example

```cpp
SharedPtr<Order> a = MakeShared<Order>(1, 99.5);
WeakPtr<Order> w = a;
{
    SharedPtr<Order> b = w.lock();
    a.use_count();               // 2
}
a.reset();                       // destroys the Order
w.expired();                     // true
static_cast<bool>(w.lock());     // false
```

## Why this matters

This exercise combines type erasure, object lifetimes and atomics, so it can fill a whole interview. Typical questions are what is in the control block, why `make_shared` is faster and what its drawback is, and which memory order each count needs.

It also explains why low-latency code avoids `std::shared_ptr` on the hot path. Each copy is an atomic read-modify-write, and when several cores copy the same pointer, they fight over the cache line that holds the count.
