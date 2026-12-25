## Task

Write the core of a test framework. `expect` is like GoogleTest's `EXPECT_TRUE`, and `require` is like `ASSERT_TRUE`.

```cpp
struct Failure {
    std::string test, message;
    bool operator==(const Failure&) const = default;
};

class Checks {
public:
    void expect(bool ok, std::string message);   // records a failure and carries on
    void require(bool ok, std::string message);  // records a failure and ends this test
};

class Runner {
public:
    void add(std::string name, std::function<void(Checks&)> body);
    std::vector<Failure> run();
};
```

You can add private members and constructors, but the tests only use what's above.

## Requirements

- `run` runs every test in the order they were added, and returns the failures in the order they happened.
- A failed `require` ends its own test at once, even when it's called from a helper function. Destructors still run, and so do the tests after it.
- If an exception derived from `std::exception` escapes from a test, record the message `threw: ` followed by `what()`. For any other exception, record `threw`. The tests after it still run.
- Failures recorded before an exception or a failed `require` are kept.
- `run` can be called again, and starts from an empty list. `add` isn't called during a run.

## Example

```cpp
Runner r;
r.add("parse", [](Checks& c) {
    c.expect(false, "price");
    c.require(false, "size");
    c.expect(false, "never reached");
});
r.run();  // {"parse", "price"}, {"parse", "size"}
```
