## Task

Return the largest number of sessions open at once, and the earliest time when that happens.

```cpp
struct Session { std::int64_t start, end; };

struct Peak {
    int count;
    std::int64_t time;
    bool operator==(const Peak&) const = default;
};

Peak peak_sessions(const std::vector<Session>& sessions);
```

## Requirements

- A session is open from `start` up to but **not including** `end`, and `start < end`.
- The sessions are in no particular order. There are up to 200,000, with times from -10^18 to 10^18.
- Return `{0, 0}` if there are none.
- O(n log n).

## Example

```cpp
peak_sessions({{1, 5}, {2, 6}, {5, 8}});  // {2, 2}
peak_sessions({{1, 5}, {5, 8}});          // {1, 1}: they never overlap
```
