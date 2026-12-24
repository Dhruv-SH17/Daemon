## Task

`std::make_shared` puts the reference count and the object in one heap block. Build a single-threaded version, like Rust's `Rc`.

```cpp
template <class T>
class Rc {
public:
    Rc() noexcept;                       // null
    // copy and move, construct and assign, and a destructor
    T* get() const noexcept;             // nullptr if null
    T& operator*() const noexcept;
    T* operator->() const noexcept;
    long use_count() const noexcept;     // 0 if null
};

template <class T, class... Args>
Rc<T> make_rc(Args&&... args);
```

## Requirements

- `make_rc` makes exactly one allocation, and forwards its arguments to `T`'s constructor.
- The object is destroyed when the last `Rc` to it goes.
- If `T`'s constructor throws, the exception is passed on and nothing leaks.
- `sizeof(Rc<T>) == sizeof(void*)`. Copying and moving never allocate.
- The object is correctly aligned, even if `T` is `alignas(64)`.
- The count needn't be atomic. Self-assignment changes nothing.

## Example

```cpp
Rc<std::string> a = make_rc<std::string>(3, 'x');
Rc<std::string> b = a;    // *b == "xxx", a.use_count() == 2
```
