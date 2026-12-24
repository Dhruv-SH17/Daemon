## Task

`Pricer` is used all over the code base, and every change to its private members rebuilds everything. Use the **pimpl** idiom: the class holds only a pointer to an `Impl` struct, which is defined in the `.cpp` file.

Here, one file stands in for both. Keep `Impl` incomplete until after the class, as it would be in a header.

```cpp
class Pricer {
public:
    explicit Pricer(std::string model);
    // copy and move, construct and assign, and a destructor

    void add_quote(double price);
    double average() const;               // 0 if there are no quotes
    const std::string& model() const;

private:
    struct Impl;                          // defined below the class
    // ...
};
```

## Requirements

- `sizeof(Pricer) == sizeof(void*)`.
- Copies are deep: changing one never affects the other.
- Moves are `noexcept` and allocate nothing. A moved-from `Pricer` can only be destroyed or assigned to.
- Self-assignment changes nothing.

## Example

```cpp
Pricer a("mid");
a.add_quote(10);
Pricer b = a;
b.add_quote(20);
a.average();   // 10
b.average();   // 15
```
