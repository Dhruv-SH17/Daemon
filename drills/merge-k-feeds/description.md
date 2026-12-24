## Task

Each feed is a list of messages in time order. Merge them all into one list in time order.

```cpp
struct Msg {
    std::int64_t ts;
    int id;
    bool operator==(const Msg&) const = default;
};

std::vector<Msg> merge_feeds(const std::vector<std::vector<Msg>>& feeds);
```

## Requirements

- Messages with equal timestamps come out in order of feed index. Within one feed, they keep their order.
- Feeds can be empty, and one feed can hold several messages with the same timestamp.
- O(N log k), for N messages in total and k feeds. Both can be as large as 400,000.

## Example

```cpp
merge_feeds({{{1, 10}, {4, 11}}, {{1, 20}, {2, 21}}});  // ids 10, 20, 21, 11
```
