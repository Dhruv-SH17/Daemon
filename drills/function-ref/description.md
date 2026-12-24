## Task

`FunctionRef` refers to a callable without owning it, as `std::string_view` does for strings. It lets a function in a `.cpp` file accept any callback without being a template.

```cpp
template <class Signature> class FunctionRef;

template <class R, class... Args>
class FunctionRef<R(Args...)> {
public:
    template <class F> FunctionRef(F&& f) noexcept;
    R operator()(Args... args) const;
};
```

## Requirements

- It refers to `f` and never copies it. The caller keeps `f` alive.
- It works with lambdas and function objects, const or not. Plain functions don't need to work.
- Changes that the callable makes to its own state are visible in the original.
- Copying a `FunctionRef` gives a second reference **to the same callable**, not to the first `FunctionRef`. It's trivially copyable.
- It's at most two pointers in size, and never allocates.
- Arguments are forwarded, so move-only arguments work.

## Example

```cpp
int total = 0;
auto add = [&](int qty) { total += qty; return total; };

FunctionRef<int(int)> f = add;
f(100);   // 100
f(50);    // 150
```
