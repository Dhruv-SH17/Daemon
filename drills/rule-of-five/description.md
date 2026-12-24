## Task

`Samples` owns an array of `double` made with `new[]`. Write its copy constructor, move constructor, copy assignment, move assignment and destructor.

```cpp
class Samples {
public:
    explicit Samples(std::size_t n);                // n zeros
    Samples(const Samples& other);
    Samples(Samples&& other) noexcept;
    Samples& operator=(const Samples& other);
    Samples& operator=(Samples&& other) noexcept;
    ~Samples();

    std::size_t size() const noexcept;
    double* data() noexcept;                        // and a const version
    double& operator[](std::size_t i) noexcept;     // and a const version
};
```

## Requirements

- Copies are independent: changing one never affects the other.
- The move operations allocate nothing. The array changes hands, so the target's `data()` is what the source's was.
- After a move into another object, the source has `size() == 0`, and can still be destroyed, assigned to and copied.
- Self-assignment, by copy or by move, keeps the contents.
- If the allocation in copy assignment throws, the target is unchanged.
- Own the array with `new[]` and `delete[]`. Don't use containers or smart pointers.

## Example

```cpp
Samples a(3);
a[0] = 1.5;
Samples b = a;              // b[0] == 1.5, and b.data() != a.data()
Samples c = std::move(a);   // takes a's array, and a.size() == 0
```
