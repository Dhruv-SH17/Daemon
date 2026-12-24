## Task

Positions are kept per account and instrument, in a `std::unordered_map`. Write the equality and hash for the key.

```cpp
struct PositionKey {
    std::uint32_t account;
    std::uint32_t instrument;
    bool operator==(const PositionKey&) const;
};

template <> struct std::hash<PositionKey>;
```

## Requirements

- Two keys are equal exactly when both fields are. Equal keys have equal hashes.
- Keys that differ get well-spread hashes, even though real ids are small, sequential and often multiples of a power of two.
- **Full hash:** for the 40,000 keys with both ids below 200, at most 5 pairs share the same 64-bit hash.
- **Low bits:** if you put 65,536 such keys into 65,536 buckets by `hash % 65536`, no bucket gets more than 16. The tests use ids that are sequential, and ids that are multiples of 1024.

## Example

```cpp
std::unordered_map<PositionKey, long> positions;
positions[{7, 1001}] += 50;
positions[{1001, 7}] += 20;       // a different key
positions.at({7, 1001});          // 50
```
