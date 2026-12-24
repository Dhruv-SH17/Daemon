## Prerequisites

**What you should already know**

- How a string class with a heap buffer works, including the null terminator
- The five special member functions, and self-assignment
- `std::string_view`

**What to study first**

- [Union declarations](https://en.cppreference.com/w/cpp/language/union), for storing one of several things in the same space
- [`std::memcpy`](https://en.cppreference.com/w/cpp/string/byte/memcpy) and [`std::memmove`](https://en.cppreference.com/w/cpp/string/byte/memmove), and what happens when ranges overlap
- What small-string optimisation is for: avoiding an allocation, and the cache miss that comes with following a pointer
- In Daemon: problem 2, Implement UniquePtr

## Task

Implement `SmallString`, a string that keeps short values inside the object and only uses the heap for longer ones. This is called the small-buffer (or small-string) optimisation.

```cpp
class SmallString {
public:
    SmallString() noexcept;
    explicit SmallString(std::string_view s);
    SmallString(const SmallString& other);
    SmallString(SmallString&& other) noexcept;
    SmallString& operator=(const SmallString& other);
    SmallString& operator=(SmallString&& other) noexcept;
    ~SmallString();

    void push_back(char c);
    void append(std::string_view s);
    void clear() noexcept;                    // keeps the capacity

    std::size_t size() const noexcept;
    bool empty() const noexcept;
    std::size_t capacity() const noexcept;    // characters that fit without reallocating
    const char* c_str() const noexcept;       // always null-terminated
    std::string_view view() const noexcept;
    char& operator[](std::size_t i);          // no bounds check
    const char& operator[](std::size_t i) const;

    friend bool operator==(const SmallString& a, const SmallString& b) noexcept;
};
```

## Requirements

**Memory**

- `sizeof(SmallString)` is at most 32 bytes.
- `capacity()` is always at least 15, not counting the null terminator.
- An operation never allocates if its result fits in the current capacity. So a string that never grows past 15 characters never allocates.
- Growth is amortised O(1). The tests allow at most 40 allocations for 100,000 calls to `push_back`.

**Copying and moving**

- A copy is independent of the original.
- Move construction and move assignment never allocate. The moved-from string is empty and can be used again.
- Moving a string of 100 or more characters takes over its heap buffer, so `c_str()` returns the same pointer in the new owner.
- Self-assignment, by copy or by move, leaves the string unchanged.

**Contents**

- `c_str()[size()]` is always `'\0'`, including for empty and moved-from strings.
- Strings may contain `'\0'` characters. The size decides where the string ends.
- The argument of `append` may point into the same string: `s.append(s.view())` doubles it. It may also be a default-constructed `std::string_view`, whose `data()` is null.

## Constraints

- `std::string` and the other standard containers aren't allowed. `std::string_view` is.
- The class isn't thread-safe.

## Example

```cpp
SmallString symbol("AAPL");      // no allocation
symbol.append(".OQ");            // still none
symbol.view();                   // "AAPL.OQ"

SmallString copy(symbol);
copy[0] = 'X';
symbol.view();                   // still "AAPL.OQ"

SmallString moved(std::move(symbol));
symbol.empty();                  // true
```

## Why this matters

Ticker symbols, venue codes and order IDs are nearly all short. Keeping them inside the object avoids the cost and the unpredictable latency of `malloc`. It also tends to avoid a cache miss, because the characters sit next to the size instead of behind a pointer.

`std::string` in all three major standard libraries does this, so interviewers ask how it works, when it stops working, and why moving a short string is no cheaper than copying it. The same technique appears in `std::function` and in many in-house containers.
